#include "core.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <map>
#include <openssl/evp.h>
#include <queue>
#include <sstream>
#include <stdexcept>
namespace sy {
void Image::validate() const {
 if(w<1||h<1||w>12000||h>12000||uint64_t(w)*h>24000000||rgb.size()!=uint64_t(w)*h*3)
  throw std::runtime_error("Invalid image or pixel limit exceeded (24 MP)");
}
std::string sha256(std::span<const uint8_t> b) {
 unsigned char digest[EVP_MAX_MD_SIZE]; unsigned int len=0;
 if(EVP_Digest(b.data(),b.size(),digest,&len,EVP_sha256(),nullptr)!=1)
  throw std::runtime_error("SHA-256 failed");
 std::ostringstream s; for(unsigned i=0;i<len;++i) s<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(digest[i]);return s.str();
}
std::string escape(std::string_view s) {
 std::string o;
 for(char c:s) switch(c){case '&':o+="&amp;";break;case '<':o+="&lt;";break;case '>':o+="&gt;";break;case '"':o+="&quot;";break;case '\'':o+="&#39;";break;default:o+=c;}
 return o;
}
namespace {
double median(std::vector<double> v) {
 if(v.empty()) return 0;
 auto m=v.begin()+v.size()/2;std::nth_element(v.begin(),m,v.end());return *m;
}
struct Tile {int x,y,w,h;double mean,gradient,noise,ela; int group;};
}
Page analyze(const Image& im,const Image* jpeg) {
 im.validate(); if(jpeg){jpeg->validate();if(jpeg->w!=im.w||jpeg->h!=im.h)throw std::runtime_error("ELA geometry mismatch");}
 Page p; p.width=im.w;p.height=im.h;
 p.notes={"Indicators are not a verdict. Repeated forms, stamps, compression, scanner and paper variations may cause alerts.",
          "Color-only variation is not listed as a localized manipulation indicator; stamps, ink and colored printing can be normal.",
          "No alert does not establish authenticity. Rescanning and low resolution can erase evidence."};
 if(im.w<160||im.h<160){p.notes.push_back("Resolution insufficient for tile comparisons.");return p;}
 const int w=im.w,h=im.h;
 std::vector<float> gray(size_t(w)*h);
 for(size_t i=0;i<gray.size();++i) gray[i]=.299f*im.rgb[3*i]+.587f*im.rgb[3*i+1]+.114f*im.rgb[3*i+2];
 std::vector<Tile> tiles;
 constexpr int block=32;
 for(int y=1;y+block<h;y+=block)for(int x=1;x+block<w;x+=block){
  double m=0,g=0,n=0,e=0; int k=0,flat=0;
  for(int j=y;j<y+block;++j)for(int i=x;i<x+block;++i){
   const size_t a=size_t(j)*w+i;double v=gray[a];
   double gx=gray[a+1]-gray[a-1], gy=gray[a+w]-gray[a-w];
   double grad=std::abs(gx)+std::abs(gy);
   m+=v;g+=grad;++k;
   if(grad<18){n+=std::abs(4*v-gray[a-1]-gray[a+1]-gray[a-w]-gray[a+w]);++flat;}
   if(jpeg)for(int q=0;q<3;++q)e+=std::abs(int(im.rgb[a*3+q])-int(jpeg->rgb[a*3+q]))/3.;
  }
  m/=k;g/=k;
  if(flat<k/4)continue;
  // Compare only similar brightness and edge-density classes.
  int group=int(m/32)*8+std::min(7,int(g/12));
  tiles.push_back({x,y,block,block,m,g,n/flat,e/k,group});
 }
 if(tiles.size()<12){p.notes.push_back("Insufficient comparable image areas.");return p;}
 p.evaluable=true;
 std::map<int,std::vector<const Tile*>> groups;
 for(auto& t:tiles)groups[t.group].push_back(&t);
 auto scan=[&](auto field,const char* engine,double floor){
  for(const auto& [id,ts]:groups){
   if(ts.size()<8)continue;
   std::vector<double> vals;for(auto t:ts)vals.push_back(t->*field);
   double med=median(vals);for(auto& v:vals)v=std::abs(v-med);
   double scale=std::max(floor,1.4826*median(vals));
   for(auto t:ts){double z=std::abs(t->*field-med)/scale;
    if(z>=5)p.regions.push_back({t->x,t->y,t->w,t->h,engine,z});
   }
  }
 };
 scan(&Tile::noise,"noise",0.7);
 if(jpeg)scan(&Tile::ela,"jpeg-ela",1.0);else p.notes.push_back("JPEG ELA not applicable to this input.");
 // Exact duplicated textured, non-overlapping 32x32 blocks. Repeated text may be legitimate.
 std::map<uint64_t,const Tile*> seen;
 for(const auto& t:tiles){
  if(t.gradient<10||t.gradient>140)continue;
  uint64_t hash=14695981039346656037ull;
  for(int y=t.y;y<t.y+t.h;++y)for(int x=t.x;x<t.x+t.w;++x)
   for(int c=0;c<3;++c){hash^=im.rgb[(size_t(y)*w+x)*3+c];hash*=1099511628211ull;}
  auto [it,inserted]=seen.emplace(hash,&t);
  if(!inserted){
   auto a=it->second; bool same=true;
   for(int y=0;y<t.h&&same;++y)
    same=std::equal(im.rgb.begin()+(size_t(t.y+y)*w+t.x)*3,im.rgb.begin()+(size_t(t.y+y)*w+t.x+t.w)*3,im.rgb.begin()+(size_t(a->y+y)*w+a->x)*3);
   if(same){p.regions.push_back({a->x,a->y,a->w,a->h,"exact-copy",1});p.regions.push_back({t.x,t.y,t.w,t.h,"exact-copy",1});}
  }
 }
 // Noise is a weak, non-specific cue. Merge adjacent anomalous tiles so the UI
 // presents one contextual area instead of a separate finding for every tile.
 std::vector<Region> noiseTiles;
 for(auto it=p.regions.begin();it!=p.regions.end();){
  if(it->engine=="noise"){noiseTiles.push_back(*it);it=p.regions.erase(it);}else ++it;
 }
 if(!noiseTiles.empty()){
  std::map<std::pair<int,int>,std::size_t> tileAt;
  for(std::size_t i=0;i<noiseTiles.size();++i)tileAt[{noiseTiles[i].x,noiseTiles[i].y}]=i;
  std::vector<bool> visited(noiseTiles.size());
  std::size_t components=0;
  for(std::size_t start=0;start<noiseTiles.size();++start){
   if(visited[start])continue;
   ++components;
   std::queue<std::size_t> pending;pending.push(start);visited[start]=true;
   int left=noiseTiles[start].x,top=noiseTiles[start].y;
   int right=left+noiseTiles[start].w,bottom=top+noiseTiles[start].h;
   double maximumSignal=noiseTiles[start].signal;
   while(!pending.empty()){
    const auto index=pending.front();pending.pop();const auto& current=noiseTiles[index];
    left=std::min(left,current.x);top=std::min(top,current.y);
    right=std::max(right,current.x+current.w);bottom=std::max(bottom,current.y+current.h);
    maximumSignal=std::max(maximumSignal,current.signal);
    for(int dy=-block;dy<=block;dy+=block)for(int dx=-block;dx<=block;dx+=block){
     if(dx==0&&dy==0)continue;
     auto neighbor=tileAt.find({current.x+dx,current.y+dy});
     if(neighbor!=tileAt.end()&&!visited[neighbor->second]){
      visited[neighbor->second]=true;pending.push(neighbor->second);
     }
    }
   }
   p.regions.push_back({left,top,right-left,bottom-top,"noise-context-cluster",maximumSignal});
  }
  p.notes.push_back("Noise tile deviations grouped into "+std::to_string(components)+
                    " contextual regions from "+std::to_string(noiseTiles.size())+
                    " tiles; noise alone is not a localized manipulation finding.");
 }
 std::stable_sort(p.regions.begin(),p.regions.end(),[](const Region& a,const Region& b){return a.signal>b.signal;});
 if(p.regions.size()>300){p.regions.resize(300);p.notes.push_back("Display capped at 300 indicators.");}
 return p;
}
}

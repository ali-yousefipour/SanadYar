#include "core.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <random>
#define CHECK(x) do {if(!(x))throw std::runtime_error(#x);}while(false)
int main(){
 using namespace sy;
 CHECK(sha256({})=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
 CHECK(escape("<&\"'")=="&lt;&amp;&quot;&#39;");
 Image blank{320,320,std::vector<uint8_t>(320*320*3,230)};
 auto p=analyze(blank);CHECK(p.evaluable);CHECK(p.regions.empty());
 Image noisy=blank;
 std::mt19937 rng(123);
 for(int y=65;y<97;++y)for(int x=65;x<97;++x){auto v=static_cast<uint8_t>(224+int(rng()%13));auto i=(y*320+x)*3;noisy.rgb[i]=noisy.rgb[i+1]=noisy.rgb[i+2]=v;}
 p=analyze(noisy);CHECK(std::any_of(p.regions.begin(),p.regions.end(),[](auto r){return r.engine=="noise-context-cluster"&&r.x==65&&r.y==65&&r.w==32&&r.h==32;}));
 Image clustered=blank;std::mt19937 clusterRng(456);
 for(int y=65;y<97;++y)for(int x=65;x<129;++x){auto v=static_cast<uint8_t>(224+int(clusterRng()%13));auto i=(y*320+x)*3;clustered.rgb[i]=clustered.rgb[i+1]=clustered.rgb[i+2]=v;}
 p=analyze(clustered);CHECK(std::count_if(p.regions.begin(),p.regions.end(),[](auto r){return r.engine=="noise-context-cluster";})==1);
 CHECK(std::any_of(p.regions.begin(),p.regions.end(),[](auto r){return r.engine=="noise-context-cluster"&&r.x==65&&r.y==65&&r.w==64&&r.h==32;}));
 Image color=blank;for(int y=97;y<129;y++)for(int x=97;x<129;x++){auto i=(y*320+x)*3;color.rgb[i]=250;color.rgb[i+1]=215;color.rgb[i+2]=220;}
 p=analyze(color);CHECK(p.evaluable&&p.regions.empty());
 CHECK(std::any_of(p.notes.begin(),p.notes.end(),[](const auto& note){return note.find("Color-only variation")!=std::string::npos;}));
 Image tiny{32,32,std::vector<uint8_t>(32*32*3,0)};CHECK(!analyze(tiny).evaluable);
 bool refused=false;try{analyze(Image{10,10,{}});}catch(const std::runtime_error&){refused=true;}CHECK(refused);
 Image cp=blank;for(int y=1;y<33;++y)for(int x=1;x<33;++x){auto v=static_cast<uint8_t>((x%8<4)?180:240);for(int c=0;c<3;c++){cp.rgb[(y*320+x)*3+c]=v;cp.rgb[((y+64)*320+x+64)*3+c]=v;}}
 p=analyze(cp);CHECK(std::any_of(p.regions.begin(),p.regions.end(),[](auto r){return r.engine=="exact-copy";}));
 p=analyze(blank,&blank);CHECK(p.regions.empty());
 std::cout<<"8 core checks passed\n";
}

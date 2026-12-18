#include "document.hpp"
#include "copy_move.hpp"
#include "jpeg_dct.hpp"
#include "presentation.hpp"
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/core.hpp>
#include <ZXing/ZXingCpp.h>
#include <ZXing/Version.h>
#include <tesseract/baseapi.h>
#include <qpdf/QPDF.hh>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <string_view>
#include <openssl/rand.h>
#include <array>
#include <chrono>
#include <cstdio>
#include <iterator>
#include <limits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif
#ifdef _WIN32
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Data.Pdf.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Storage.Streams.h>
#endif
namespace sy {
namespace fs=std::filesystem;
namespace {
std::vector<uint8_t> read(const fs::path& p,size_t cap){
 std::ifstream f(p,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("Cannot open input");
 auto n=f.tellg();if(n<=0||uint64_t(n)>cap)throw std::runtime_error("Empty input or file size limit exceeded");
 std::vector<uint8_t> b(static_cast<size_t>(n));f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),n))throw std::runtime_error("Input read failed");return b;
}
std::string u8(const fs::path& p){auto s=p.u8string();return {s.begin(),s.end()};}
fs::path pathFromUtf8(std::string_view bytes){
 std::u8string value;value.reserve(bytes.size());
 for(const unsigned char byte:bytes)value.push_back(static_cast<char8_t>(byte));
 return fs::path(std::move(value));
}
Image rgb(const cv::Mat& bgr){
 if(bgr.empty()||bgr.type()!=CV_8UC3||uint64_t(bgr.cols)*bgr.rows>24000000)throw std::runtime_error("Invalid or oversized decoded image");
 cv::Mat r;cv::cvtColor(bgr,r,cv::COLOR_BGR2RGB);return {r.cols,r.rows,std::vector<uint8_t>(r.data,r.data+r.total()*3)};
}
bool readTessdataFile(const char* filename,std::vector<char>* data){
 if(!filename||!data)return false;
 try{
  // Tesseract's default reader uses narrow file APIs on Windows. The C++20
  // filesystem path overload keeps UTF-8 tessdata paths native on Windows.
  std::ifstream input(pathFromUtf8(filename),std::ios::binary|std::ios::ate);
  if(!input)return false;
  const auto end=input.tellg();if(end==std::ifstream::pos_type(-1))return false;
  const auto length=static_cast<std::streamoff>(end);
  constexpr std::uint64_t maxTessdataFileBytes=64ull*1024*1024;
  if(length<=0||static_cast<std::uint64_t>(length)>maxTessdataFileBytes)return false;
  std::vector<char> contents(static_cast<std::size_t>(length));input.seekg(0);
  if(!input.read(contents.data(),static_cast<std::streamsize>(contents.size())))return false;
  *data=std::move(contents);return true;
 }catch(...){return false;}
}
void dimensions(uint64_t w,uint64_t h){
 if(!w||!h||w>12000||h>12000||w*h>24000000)throw std::runtime_error("Raster dimensions exceed safety limit");
}
constexpr unsigned maxBarcodeSymbolsPerPage=8;
constexpr unsigned maxBarcodeSymbolsPerDocument=64;
constexpr size_t maxBarcodePreviewBytes=2048;
constexpr size_t maxBarcodeHashBytes=16*1024;

std::string safeBarcodePreview(std::string_view input,bool& truncated){
 std::string output;output.reserve(std::min(input.size(),maxBarcodePreviewBytes));truncated=false;
 auto append=[&](std::string_view piece){
  if(output.size()+piece.size()>maxBarcodePreviewBytes){truncated=true;return false;}
  output.append(piece);return true;
 };
 auto hexByte=[](unsigned value){constexpr char digits[]="0123456789ABCDEF";std::string escaped="\\x00";escaped[2]=digits[(value>>4)&15];escaped[3]=digits[value&15];return escaped;};
 auto unicodeEscape=[](std::uint32_t value){
  char escaped[12]{};
  if(value<=0xffff)std::snprintf(escaped,sizeof(escaped),"\\u%04X",static_cast<unsigned>(value));
  else std::snprintf(escaped,sizeof(escaped),"\\U%08X",static_cast<unsigned>(value));
  return std::string(escaped);
 };
 for(size_t i=0;i<input.size();){
  const auto b0=static_cast<unsigned char>(input[i]);
  if(b0<0x80){
   std::string token;
   if(b0=='\n')token="\\n";else if(b0=='\r')token="\\r";else if(b0=='\t')token="\\t";
   else if(b0<0x20||b0==0x7f)token=hexByte(b0);else token.push_back(static_cast<char>(b0));
   if(!append(token))break;++i;continue;
  }
  unsigned length=0;std::uint32_t cp=0;
  if(b0>=0xc2&&b0<=0xdf){length=2;cp=b0&0x1f;}
  else if(b0>=0xe0&&b0<=0xef){length=3;cp=b0&0x0f;}
  else if(b0>=0xf0&&b0<=0xf4){length=4;cp=b0&0x07;}
  bool valid=length&&i+length<=input.size();
  if(valid){
   for(unsigned j=1;j<length;++j){const auto next=static_cast<unsigned char>(input[i+j]);if((next&0xc0)!=0x80){valid=false;break;}cp=(cp<<6)|(next&0x3f);}
   if((length==2&&cp<0x80)||(length==3&&cp<0x800)||(length==4&&cp<0x10000)||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))valid=false;
  }
  if(!valid){const auto token=hexByte(b0);if(!append(token))break;++i;continue;}
  const bool c1=cp>=0x80&&cp<=0x9f;
  const bool bidi=(cp==0x061c)||(cp==0x200e)||(cp==0x200f)||(cp>=0x202a&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069);
  const bool invisible=(cp==0x200b)||(cp==0x200d)||(cp==0xfeff);
  if(c1||bidi||invisible){const auto token=unicodeEscape(cp);if(!append(token))break;}
  else if(!append(input.substr(i,length)))break;
  i+=length;
 }
 return output;
}

struct BarcodeScan {
 EngineResult result;
 std::vector<Region> regions;
 std::vector<std::string> notes;
 std::vector<BarcodePayload> payloads;
};

BarcodeScan scanBarcodes(const cv::Mat& bgr,unsigned pageIndex,unsigned& documentSymbolCount,const AnalysisControl& control){
 using Clock=std::chrono::steady_clock;
 const auto started=Clock::now();BarcodeScan scan;auto& result=scan.result;
 result.id="zxing-barcode-reader";result.version=ZXing::Version();result.page_index=pageIndex;
 result.settings={{"formats","ZXing supported formats"},{"max_symbols_per_page",std::to_string(maxBarcodeSymbolsPerPage)},
  {"max_symbols_per_document",std::to_string(maxBarcodeSymbolsPerDocument)},{"max_preview_bytes_per_symbol",std::to_string(maxBarcodePreviewBytes)},
  {"report_payload_policy","omitted by default; explicit report opt-in"},
  {"scan_input","BGR source raster; offline"},{"try_harder","false"},{"try_rotate","true"}};
 result.limitations={"Decoded content is unverified data; no issuer, signature, URL, or official registry is checked.",
  "The position refers to the decoded symbol in the analyzed source raster and is not a manipulation region.",
  "A barcode may be absent, unreadable, copied, forged, or validly encoded; decoding does not establish document authenticity.",
  "Decoded text is retained only as a capped local-memory preview and is omitted from reports unless explicitly requested."};
 const auto finish=[&](){result.elapsed_ms=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-started).count());};
 if(documentSymbolCount>=maxBarcodeSymbolsPerDocument){
  result.status=EngineStatus::insufficient_input;result.limitations.push_back("Document symbol cap reached; this page was not scanned.");
  scan.notes.push_back("ZXing barcode scan skipped because the document symbol cap was reached.");finish();return scan;
 }
 try{
  control.checkpoint();
  if(bgr.empty()||bgr.type()!=CV_8UC3||bgr.cols<=0||bgr.rows<=0||
     static_cast<std::uint64_t>(bgr.cols)*static_cast<std::uint64_t>(bgr.rows)>AnalysisBudget::maxPagePixels||
     bgr.step[0]>static_cast<std::size_t>(std::numeric_limits<int>::max())||
     bgr.step[0]*static_cast<std::size_t>(bgr.rows)>static_cast<std::size_t>(std::numeric_limits<int>::max()))
   throw std::runtime_error("Invalid or oversized barcode raster");
  const unsigned pageCap=std::min(maxBarcodeSymbolsPerPage,maxBarcodeSymbolsPerDocument-documentSymbolCount);
  const int dataSize=static_cast<int>(bgr.step[0]*static_cast<std::size_t>(bgr.rows));
  ZXing::ImageView image(bgr.data,dataSize,bgr.cols,bgr.rows,ZXing::ImageFormat::BGR,static_cast<int>(bgr.step[0]),3);
  auto options=ZXing::ReaderOptions().maxNumberOfSymbols(static_cast<std::uint8_t>(pageCap))
   .textMode(ZXing::TextMode::Escaped).tryHarder(false).tryRotate(true).tryDownscale(true).tryDenoise(false);
  const auto barcodes=ZXing::ReadBarcodes(image,options);
  control.checkpoint();
  result.status=EngineStatus::analyzed;
  unsigned decoded=0;
  for(const auto& barcode:barcodes){
   if(!barcode.isValid()||decoded>=pageCap)continue;
   ++decoded;++documentSymbolCount;
   const auto& quad=barcode.position();
   const std::array<ZXing::PointI,4> points={quad.topLeft(),quad.topRight(),quad.bottomRight(),quad.bottomLeft()};
   int left=points[0].x,right=points[0].x,top=points[0].y,bottom=points[0].y;
   for(const auto& point:points){left=std::min(left,point.x);right=std::max(right,point.x);top=std::min(top,point.y);bottom=std::max(bottom,point.y);}
   left=std::clamp(left,0,bgr.cols);right=std::clamp(right,0,bgr.cols);top=std::clamp(top,0,bgr.rows);bottom=std::clamp(bottom,0,bgr.rows);
   if(right>left&&bottom>top)scan.regions.push_back({left,top,right-left,bottom-top,"zxing-barcode",0.0});
   std::ostringstream where;where<<"symbol="<<decoded<<"; format="<<ZXing::ToString(barcode.format())<<"; raster-quad=";
   for(size_t point=0;point<points.size();++point){if(point)where<<';';where<<points[point].x<<','<<points[point].y;}
   const auto format=ZXing::ToString(barcode.format());
   result.evidence.push_back(where.str());
   const auto& bytes=barcode.bytes();
   result.evidence.push_back("symbol="+std::to_string(decoded)+"; payload-bytes="+std::to_string(bytes.size()));
   std::string payloadHash;
   if(bytes.size()<=maxBarcodeHashBytes)payloadHash=sha256(bytes);
   bool truncated=false;auto preview=safeBarcodePreview(barcode.text(ZXing::TextMode::Escaped),truncated);
   scan.payloads.push_back({pageIndex,format,static_cast<std::uint64_t>(bytes.size()),std::move(payloadHash),preview,truncated});
   scan.notes.push_back("ZXing QR/barcode symbol decoded ["+format+"]; payload text is available only by explicit report opt-in.");
  }
  result.evidence.push_back("decoded-symbols="+std::to_string(decoded));
  if(barcodes.size()>=pageCap)result.limitations.push_back("Per-page symbol limit may have truncated further detections.");
 }catch(const AnalysisCancelled&){throw;}
 catch(const std::bad_alloc&){throw;}
 catch(const std::exception&){
  result.status=EngineStatus::insufficient_input;
  result.limitations.push_back("Barcode decoder could not complete this page.");
  scan.notes.push_back("ZXing barcode decoding could not complete on this page.");
 }
 finish();return scan;
}

void addExifEvidence(EngineResult& result,bool& truncated,std::string evidence){
 if(result.evidence.size()<48)result.evidence.push_back(std::move(evidence));else truncated=true;
}
void parseExifTiff(std::span<const uint8_t> tiff,EngineResult& result,size_t segmentIndex,size_t tiffBaseOffset,bool& truncated){
 if(tiff.size()<8)throw std::runtime_error("Truncated TIFF header");
 const bool little=tiff[0]=='I'&&tiff[1]=='I';
 if(!little&&!(tiff[0]=='M'&&tiff[1]=='M'))throw std::runtime_error("Invalid TIFF byte order");
 auto u16=[&](size_t offset)->uint32_t{
  if(offset>tiff.size()||tiff.size()-offset<2)throw std::runtime_error("Truncated EXIF value");
  return little?uint32_t(tiff[offset])|(uint32_t(tiff[offset+1])<<8):(uint32_t(tiff[offset])<<8)|tiff[offset+1];
 };
 auto u32=[&](size_t offset)->uint32_t{
  if(offset>tiff.size()||tiff.size()-offset<4)throw std::runtime_error("Truncated EXIF offset");
  return little?u16(offset)|(u16(offset+2)<<16):(u16(offset)<<16)|u16(offset+2);
 };
 if(u16(2)!=42)throw std::runtime_error("Unsupported TIFF identifier");
 const auto ifd0=u32(4);if(ifd0<8)throw std::runtime_error("Invalid IFD0 offset");
 addExifEvidence(result,truncated,"APP1["+std::to_string(segmentIndex)+"] EXIF/TIFF signature present (header-byte-offset="+std::to_string(tiffBaseOffset)+")");
 std::array<std::optional<std::string>,3> timestamps{};std::uint32_t exifIfd=0;
 auto readIfd=[&](size_t offset,bool exifDirectory)->std::uint32_t{
  if(offset>tiff.size()||tiff.size()-offset<2)throw std::runtime_error("IFD offset outside APP1");
  const size_t count=u16(offset),entries=offset+2;
  if(count>1024||tiff.size()-entries<4||count>(tiff.size()-entries-4)/12)throw std::runtime_error("Invalid EXIF IFD size");
  for(size_t index=0;index<count;++index){
   const size_t entry=entries+index*12;const auto tag=u16(entry),type=u16(entry+2);const auto valueCount=u32(entry+4);const size_t valueField=entry+8;
   if(!exifDirectory&&tag==0x8769&&type==4&&valueCount==1)exifIfd=u32(valueField);
   if(!exifDirectory&&tag==0x8825&&type==4&&valueCount==1&&u32(valueField))
    addExifEvidence(result,truncated,"GPS IFD pointer present at byte="+std::to_string(tiffBaseOffset+entry+8)+"; target not followed and coordinates were not extracted");
   const char* name=nullptr;
   switch(tag){case 0x010f:name="Make";break;case 0x0110:name="Model";break;case 0x0112:name="Orientation";break;
    case 0x0100:name="ImageWidth";break;case 0x0101:name="ImageLength";break;case 0x0131:name="Software";break;
    case 0x0132:name="DateTime";break;case 0x9003:name="DateTimeOriginal";break;case 0x9004:name="DateTimeDigitized";break;}
   if(!name)continue;
   std::string value;size_t dataOffset=valueField;
   if(type==2&&valueCount>0&&valueCount<=256){
    dataOffset=valueCount<=4?valueField:u32(valueField);
    if(dataOffset>tiff.size()||valueCount>tiff.size()-dataOffset)throw std::runtime_error("EXIF ASCII value outside APP1");
    value.reserve(valueCount);
    for(size_t k=0;k<valueCount;++k){const auto c=tiff[dataOffset+k];if(!c)break;value.push_back(c>=0x20&&c<=0x7e?static_cast<char>(c):'?');}
    while(!value.empty()&&value.back()==' ')value.pop_back();
    if(!value.empty()&&(tag==0x0132||tag==0x9003||tag==0x9004)){
     const size_t timestampIndex=tag==0x0132?0:tag==0x9003?1:2;
     if(timestamps[timestampIndex]&&*timestamps[timestampIndex]!=value)
      addExifEvidence(result,truncated,"Duplicate EXIF "+std::string(name)+" entries differ at byte="+std::to_string(tiffBaseOffset+entry)+"; context is required");
     else if(!timestamps[timestampIndex])timestamps[timestampIndex]=value;
    }
   }else if(valueCount==1&&type==3)value=std::to_string(u16(valueField));
   else if(valueCount==1&&type==4)value=std::to_string(u32(valueField));
   if(!value.empty())addExifEvidence(result,truncated,"APP1["+std::to_string(segmentIndex)+"] "+name+"="+value+" (entry-byte-offset="+std::to_string(tiffBaseOffset+entry)+", value-byte-offset="+std::to_string(tiffBaseOffset+dataOffset)+")");
  }
  const size_t next=entries+count*12;return u32(next);
 };
 const auto nextIfd=readIfd(ifd0,false);
 if(exifIfd)readIfd(exifIfd,true);
 if(nextIfd)addExifEvidence(result,truncated,"IFD1/thumbnail pointer present at byte="+std::to_string(tiffBaseOffset+ifd0+2+static_cast<size_t>(u16(ifd0))*12)+"; thumbnail not extracted");
 std::optional<std::string> firstTimestamp;
 if(std::any_of(timestamps.begin(),timestamps.end(),[&](const auto& value){
   if(!value)return false;
   if(!firstTimestamp){firstTimestamp=*value;return false;}
   return *value!=*firstTimestamp;
  }))
   addExifEvidence(result,truncated,"EXIF date/time strings differ; context is required");
}
void probe(const std::vector<uint8_t>& b,std::vector<std::string>* notes=nullptr,EngineResult* jpegQuantization=nullptr,EngineResult* exifMetadata=nullptr){
 auto u16=[&](size_t k,bool le=false)->uint32_t{if(k>b.size()||b.size()-k<2)throw std::runtime_error("Truncated raster header");return le?b[k]|(uint32_t(b[k+1])<<8):(uint32_t(b[k])<<8)|b[k+1];};
 auto u32=[&](size_t k,bool le=false)->uint32_t{if(k>b.size()||b.size()-k<4)throw std::runtime_error("Truncated raster header");return le?u16(k,true)|(u16(k+2,true)<<16):(u16(k)<<16)|u16(k+2);};
 constexpr std::array<uint8_t,8> pngSignature{137,80,78,71,13,10,26,10};
 if(b.size()>=24&&std::equal(pngSignature.begin(),pngSignature.end(),b.begin())){
  if(u32(8)!=13||u32(12)!=0x49484452u)throw std::runtime_error("Invalid PNG IHDR");
  dimensions(u32(16),u32(20));return;
 }
 if(b.size()>=4&&b[0]==255&&b[1]==216){
  std::uint64_t quantElapsed=0,exifElapsed=0;bool exifPresent=false,exifParsed=false,exifMalformed=false,exifEvidenceTruncated=false;size_t exifSegmentIndex=0,exifSegmentsSeen=0;
  if(jpegQuantization){
   jpegQuantization->id="jpeg-quantization-tables";jpegQuantization->version="1.0";
   jpegQuantization->status=EngineStatus::insufficient_input;
   jpegQuantization->settings={{"source","Original JPEG byte stream"},{"scope","DQT definitions before the first SOS marker"},{"table_order","JPEG zigzag order as stored"}};
   jpegQuantization->limitations={"Embedded quantization tables describe this JPEG encoding; they do not prove camera origin, editing, or authenticity.",
                                  "This engine extracts tables only. It does not detect single/double compression or compare against a camera database.",
                                  "Progressive-stream table redefinitions after the first scan are not included."};
  }
  if(exifMetadata){
   exifMetadata->id="jpeg-exif-metadata";exifMetadata->version="1.0";exifMetadata->status=EngineStatus::insufficient_input;
   exifMetadata->settings={{"source","Original JPEG APP1 EXIF bytes"},{"scope","IFD0 and Exif sub-IFD; selected basic tags"},{"offsets","Zero-based absolute file byte offsets; TIFF-relative value pointers are resolved"},{"gps","Directory presence only; coordinates not extracted"}};
   exifMetadata->limitations={"EXIF values are unauthenticated and may be absent, changed, or copied; they do not prove device or capture time.",
                              "Only Make, Model, Software, DateTime, DateTimeOriginal, DateTimeDigitized, dimensions, and Orientation are extracted.",
                              "Only ASCII values up to 256 bytes and scalar SHORT/LONG values are decoded; other TIFF field types and larger values are omitted.",
                              "GPS values, MakerNotes, XMP/IPTC payloads, and thumbnail bytes are not extracted.",
                              "Only EXIF APP1 segments before the first JPEG scan are examined.",
                              "Different timestamp strings may have legitimate causes; no timezone normalization is performed."};
  }
  struct QuantTable { unsigned precision{}; std::array<std::uint16_t,64> values{}; unsigned definitions{}; };
  std::array<std::optional<QuantTable>,4> quantTables{};unsigned quantDefinitions=0;
  std::array<bool,4> referencedQuantTables{};
  bool found=false;size_t i=2;
  while(i<b.size()){
   if(b[i++]!=255)throw std::runtime_error("Invalid JPEG marker");
   while(i<b.size()&&b[i]==255)++i;if(i>=b.size())break;
   uint8_t m=b[i++];if(m==0xda||m==0xd9)break;
   if(m==0x01||(m>=0xd0&&m<=0xd7))continue;
   const size_t n=u16(i);if(n<2||n>b.size()-i)throw std::runtime_error("Truncated JPEG segment");
   if((m>=0xc0&&m<=0xcf)&&m!=0xc4&&m!=0xc8&&m!=0xcc){
    if(n<8||found)throw std::runtime_error("Invalid or multiple JPEG frame headers");dimensions(u16(i+5),u16(i+3));found=true;
    const unsigned components=b[i+7];
    if(!components||n<8+3*components)throw std::runtime_error("Invalid JPEG frame components");
    if(jpegQuantization){
     jpegQuantization->evidence.push_back("SOF component count="+std::to_string(components));
     for(unsigned c=0;c<std::min(components,16u);++c){
      const size_t at=i+8+3*c;const unsigned id=b[at],sampling=b[at+1],table=b[at+2];
      if((sampling>>4)==0||(sampling&15)==0||table>3)throw std::runtime_error("Invalid JPEG component descriptor");
      referencedQuantTables[table]=true;
      jpegQuantization->evidence.push_back("SOF component id="+std::to_string(id)+" sampling="+std::to_string(sampling>>4)+"x"+std::to_string(sampling&15)+" quant-table="+std::to_string(table));
     }
     if(components>16)jpegQuantization->evidence.push_back("SOF component descriptors beyond the first 16 were omitted.");
    }
   }
   if(m==0xdb&&jpegQuantization){
    const auto tableStart=std::chrono::steady_clock::now();
    size_t q=i+2;const size_t end=i+n;if(q==end)throw std::runtime_error("Empty JPEG quantization-table segment");
    while(q<end){
     const unsigned info=b[q++],precision=info>>4,table=info&15;
     if(precision>1||table>3||quantDefinitions>=64)throw std::runtime_error("Invalid JPEG quantization-table header");
     const size_t bytesPerValue=precision?2:1,needed=64*bytesPerValue;
     if(needed>end-q)throw std::runtime_error("Truncated JPEG quantization table");
     QuantTable decoded;decoded.precision=precision;decoded.definitions=quantTables[table]?quantTables[table]->definitions+1:1;
     for(auto& value:decoded.values){
      const auto rawValue=precision?((std::uint32_t(b[q])<<8)|b[q+1]):std::uint32_t(b[q]);
      value=static_cast<std::uint16_t>(rawValue);q+=bytesPerValue;
      if(!value)throw std::runtime_error("Zero JPEG quantization value");
     }
     quantTables[table]=decoded;++quantDefinitions;
    }
    quantElapsed+=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-tableStart).count());
   }
   if((notes||exifMetadata)&&m==0xe1&&n>=8){
    std::string app(reinterpret_cast<const char*>(b.data()+i+2),n-2);
    const bool exifPrefix=app.rfind("Exif",0)==0;
    if(exifPrefix&&notes&&notes->size()<64)notes->push_back("JPEG EXIF marker present; metadata is not authenticated.");
    if(app.find("http://ns.adobe.com/xap/1.0/")!=std::string::npos&&notes&&notes->size()<64)notes->push_back("JPEG XMP marker present; metadata is not authenticated.");
    if(exifMetadata&&app.size()>=6&&app.compare(0,6,std::string("Exif\0\0",6))==0){
     exifPresent=true;const size_t currentSegment=exifSegmentIndex++;
     if(exifSegmentsSeen++<8){
      const auto exifStart=std::chrono::steady_clock::now();
      try{parseExifTiff(std::span<const uint8_t>(b.data()+i+8,n-8),*exifMetadata,currentSegment,i+8,exifEvidenceTruncated);exifParsed=true;}
      catch(const std::runtime_error& error){exifMalformed=true;addExifEvidence(*exifMetadata,exifEvidenceTruncated,"APP1["+std::to_string(currentSegment)+"] EXIF parse incomplete: "+error.what());}
      exifElapsed+=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-exifStart).count());
     }else exifEvidenceTruncated=true;
    }
    if(notes&&notes->size()<64){
     std::transform(app.begin(),app.end(),app.begin(),[](unsigned char c){return char(std::tolower(c));});
     if(app.find("photoshop")!=std::string::npos||app.find("gimp")!=std::string::npos)notes->push_back("Editor-related string in JPEG APP1 metadata (not proof of forgery).");
    }
   }
   i+=n;
  }
  if(!found)throw std::runtime_error("JPEG frame missing");
  if(jpegQuantization){
   bool missingReferencedTable=false;
   for(size_t id=0;id<referencedQuantTables.size();++id)if(referencedQuantTables[id]&&!quantTables[id]){
    jpegQuantization->evidence.push_back("SOF references missing pre-scan DQT id="+std::to_string(id));missingReferencedTable=true;
   }
   if(quantDefinitions){
    jpegQuantization->status=missingReferencedTable?EngineStatus::insufficient_input:EngineStatus::analyzed;
    jpegQuantization->evidence.push_back("DQT definitions before first SOS="+std::to_string(quantDefinitions));
    for(size_t id=0;id<quantTables.size();++id)if(quantTables[id]){
     const auto& table=*quantTables[id];std::string evidence="DQT id="+std::to_string(id)+" precision="+(table.precision?"16":"8")+"-bit definitions="+std::to_string(table.definitions)+" zigzag-values=";
     for(size_t k=0;k<table.values.size();++k){if(k)evidence+=",";evidence+=std::to_string(table.values[k]);}
     jpegQuantization->evidence.push_back(std::move(evidence));
    }
   }else jpegQuantization->limitations.push_back("No DQT table was found before the first scan marker.");
   jpegQuantization->elapsed_ms=quantElapsed;
  }
  if(exifMetadata){
   if(!exifPresent)addExifEvidence(*exifMetadata,exifEvidenceTruncated,"No EXIF APP1 segment present.");
   if(exifEvidenceTruncated)exifMetadata->limitations.push_back("EXIF evidence output was capped to a bounded number of fields and segments.");
   if(exifMalformed)exifMetadata->limitations.push_back("At least one EXIF APP1 block was malformed or outside the segment bounds.");
   exifMetadata->status=exifParsed&&!exifMalformed?EngineStatus::analyzed:EngineStatus::insufficient_input;
   exifMetadata->elapsed_ms=exifElapsed;
  }
  return;
 }
 if(b.size()>=8&&((b[0]=='I'&&b[1]=='I')||(b[0]=='M'&&b[1]=='M'))){
  bool le=b[0]=='I';if(u16(2,le)!=42)throw std::runtime_error("Unsupported TIFF variant");
  size_t i=u32(4,le);auto count=u16(i,le);i+=2;uint32_t w=0,h=0;
  if(count>4096||i>b.size()||size_t(count)*12>b.size()-i)throw std::runtime_error("Invalid TIFF directory");
  for(unsigned k=0;k<count;++k,i+=12){auto tag=u16(i,le),type=u16(i+2,le);if((tag==256||tag==257)&&u32(i+4,le)==1){
   auto v=type==3?u16(i+8,le):type==4?u32(i+8,le):0;
   if(tag==256){if(w||!v)throw std::runtime_error("Invalid TIFF width");w=v;}
   else {if(h||!v)throw std::runtime_error("Invalid TIFF height");h=v;}
  }}dimensions(w,h);return;
 }
 // Only known headers are decoded, including the default WinRT PDF render JPEG/PNG.
 throw std::runtime_error("Unknown raster signature");
}
cv::Mat decode(const std::vector<uint8_t>& b){
 probe(b);auto m=cv::imdecode(b,cv::IMREAD_COLOR|cv::IMREAD_IGNORE_ORIENTATION);
 if(m.empty())throw std::runtime_error("Cannot decode image");
 dimensions(m.cols,m.rows);return m;
}
void page(Document& d,const cv::Mat& bgr,bool jpeg,tesseract::TessBaseAPI* ocr,cv::dnn::Net* net,AnalysisBudget& budget,unsigned previewEdge,unsigned pageIndex,unsigned& documentSymbolCount,const AnalysisControl& control){
 control.checkpoint();budget.consume(bgr.cols,bgr.rows);
 auto image=rgb(bgr);Image roundtrip;const Image* jp=nullptr;
 if(jpeg){std::vector<uint8_t> bytes;if(cv::imencode(".jpg",bgr,bytes,{cv::IMWRITE_JPEG_QUALITY,90})){roundtrip=rgb(decode(bytes));jp=&roundtrip;}}
 control.checkpoint();auto p=analyze(image,jp);analyzeCopyMoveSift(bgr,p);control.checkpoint();
 auto barcodeScan=scanBarcodes(bgr,pageIndex,documentSymbolCount,control);
 p.regions.insert(p.regions.end(),barcodeScan.regions.begin(),barcodeScan.regions.end());
 p.notes.insert(p.notes.end(),barcodeScan.notes.begin(),barcodeScan.notes.end());
 d.barcode_payloads.insert(d.barcode_payloads.end(),std::make_move_iterator(barcodeScan.payloads.begin()),std::make_move_iterator(barcodeScan.payloads.end()));
 d.engine_results.push_back(std::move(barcodeScan.result));
 if(net){
  // Optional externally validated patch classifier: RGB float [0,1], NCHW 1x3x128x128,
  // one scalar sigmoid output. No model is bundled or implied.
  int count=0;for(int y=0;y+128<=bgr.rows&&count<4096;y+=128)for(int x=0;x+128<=bgr.cols&&count<4096;x+=128){
   control.checkpoint();++count;auto patch=bgr(cv::Rect(x,y,128,128));
   net->setInput(cv::dnn::blobFromImage(patch,1./255,cv::Size(128,128),cv::Scalar(),true,false));
   auto out=net->forward();if(out.total()!=1||out.type()!=CV_32F)throw std::runtime_error("Unsupported ONNX model output");
   float score=out.ptr<float>()[0];if(!std::isfinite(score)||score<0||score>1)throw std::runtime_error("Invalid model score");
   if(score>=.8f&&p.regions.size()<500)p.regions.push_back({x,y,128,128,"external-model",score});
  }
  p.notes.push_back("External model scores are uncalibrated unless independently validated; border patches may be omitted.");
 }
 d.pages.push_back(std::move(p));cv::Mat preview;
 double scale=std::min(1.,double(previewEdge)/std::max(bgr.cols,bgr.rows));
 cv::resize(bgr,preview,cv::Size(std::max(1,int(bgr.cols*scale)),std::max(1,int(bgr.rows*scale))),0,0,cv::INTER_AREA);d.previews.push_back(rgb(preview));
 control.checkpoint();if(ocr){ocr->SetImage(image.rgb.data(),image.w,image.h,3,image.w*3);ocr->SetSourceResolution(300);
  std::unique_ptr<char[]> text(ocr->GetUTF8Text());
  constexpr size_t maxText=1024*1024;size_t length=0;
  if(text)while(length<maxText&&text[length])++length;
  if(length==maxText){while(length&&(static_cast<unsigned char>(text[length])&0xc0)==0x80)--length;d.pages.back().notes.push_back("OCR output truncated at 1 MiB per page.");}
  d.ocr.emplace_back(text?std::string(text.get(),length):std::string{});ocr->Clear();
 }else d.ocr.emplace_back();
}
#ifdef _WIN32
void pdfPages(Document& d,const std::vector<uint8_t>& bytes,tesseract::TessBaseAPI* ocr,cv::dnn::Net* net,AnalysisBudget& budget,unsigned& documentSymbolCount,const AnalysisControl& control){
 control.checkpoint();
 using namespace winrt;using namespace Windows::Storage::Streams;using namespace Windows::Data::Pdf;
 InMemoryRandomAccessStream input;DataWriter writer(input);writer.WriteBytes(array_view<const uint8_t>(bytes.data(),bytes.data()+bytes.size()));writer.StoreAsync().get();writer.FlushAsync().get();writer.DetachStream();input.Seek(0);
 auto doc=PdfDocument::LoadFromStreamAsync(input).get();
 const auto total=doc.PageCount();const auto edge=AnalysisBudget::previewEdge(total);
 control.notify(0,total);
 for(uint32_t i=0;i<total;++i){
  control.checkpoint();auto pg=doc.GetPage(i);auto sz=pg.Size();
  if(!std::isfinite(sz.Width)||!std::isfinite(sz.Height)||sz.Width<=0||sz.Height<=0)throw std::runtime_error("Invalid PDF page geometry");
  double scale=std::min(3508./std::max(sz.Width,sz.Height),3.125);
  const auto width=std::max(1u,uint32_t(sz.Width*scale)),height=std::max(1u,uint32_t(sz.Height*scale));
  budget.ensure(width,height);
  PdfPageRenderOptions opt;opt.BitmapEncoderId(Windows::Graphics::Imaging::BitmapEncoder::PngEncoderId());opt.DestinationWidth(width);opt.DestinationHeight(height);
  InMemoryRandomAccessStream output;pg.RenderToStreamAsync(output,opt).get();output.Seek(0);
  if(!output.Size()||output.Size()>64*1024*1024)throw std::runtime_error("Rendered PDF page size exceeded");
  DataReader reader(output);auto len=uint32_t(output.Size());if(reader.LoadAsync(len).get()!=len)throw std::runtime_error("PDF rendering read failed");
  std::vector<uint8_t> b(len);reader.ReadBytes(array_view<uint8_t>(b.data(),b.data()+b.size()));control.checkpoint();page(d,decode(b),false,ocr,net,budget,edge,i,documentSymbolCount,control);pg.Close();control.notify(i+1,total);
 }
 d.notes.push_back("PDF pages rendered at up to 300 DPI / 3508px. Pixel findings refer to rendered pages, not original embedded image pixels.");
}
#endif
}
Document inspect(const fs::path& path,const fs::path& tessdata,const fs::path& model,const AnalysisControl& control){
 control.checkpoint();auto bytes=read(path,64*1024*1024);Document d;d.hash=sha256(bytes);AnalysisBudget budget;unsigned documentSymbolCount=0;control.checkpoint();
 std::unique_ptr<tesseract::TessBaseAPI> ocr;
 if(!tessdata.empty()){ocr=std::make_unique<tesseract::TessBaseAPI>();auto dir=u8(tessdata);
  // Require both languages, never silently report that Farsi was used when it was unavailable.
  if(!fs::exists(tessdata/"fas.traineddata")||!fs::exists(tessdata/"eng.traineddata")||ocr->Init(dir.c_str(),0,"fas+eng",tesseract::OEM_LSTM_ONLY,nullptr,0,nullptr,nullptr,false,&readTessdataFile)!=0){ocr.reset();d.notes.push_back("OCR unavailable: Persian/English traineddata missing or initialization failed.");}
 }else d.notes.push_back("OCR not requested.");
 std::unique_ptr<cv::dnn::Net> net;
 if(!model.empty()){auto mb=read(model,16*1024*1024);d.notes.push_back("External ONNX SHA-256: "+sha256(mb));net=std::make_unique<cv::dnn::Net>(cv::dnn::readNetFromONNX(reinterpret_cast<const char*>(mb.data()),mb.size()));}
 else d.notes.push_back("AI model not supplied; no AI inference performed.");
 bool pdf=bytes.size()>=5&&std::equal(bytes.begin(),bytes.begin()+5,"%PDF-");
 bool jpeg=bytes.size()>=3&&bytes[0]==0xff&&bytes[1]==0xd8&&bytes[2]==0xff;
 bool png=bytes.size()>=8&&bytes[0]==137&&bytes[1]=='P'&&bytes[2]=='N'&&bytes[3]=='G';
 bool tiff=bytes.size()>=4&&((bytes[0]=='I'&&bytes[1]=='I'&&bytes[2]==42&&bytes[3]==0)||(bytes[0]=='M'&&bytes[1]=='M'&&bytes[2]==0&&bytes[3]==42));
 if(pdf){
  control.checkpoint();d.format="PDF";QPDF q;q.processMemoryFile("input",reinterpret_cast<const char*>(bytes.data()),bytes.size());
  if(q.isEncrypted())throw std::runtime_error("Encrypted PDF is not supported; provide an authorized decrypted copy");
  control.checkpoint();
  auto info=q.getTrailer().getKey("/Info");
  if(info.isDictionary())for(auto key:{"/Creator","/Producer","/CreationDate","/ModDate"}){auto v=info.getKey(key);if(v.isString())d.notes.push_back(std::string("PDF metadata ")+key+": "+v.getUTF8Value());}
  auto root=q.getRoot();if(root.hasKey("/AcroForm"))d.notes.push_back("PDF contains an AcroForm. Digital signatures are not cryptographically validated by this version.");
  if(q.getWarnings().size())d.notes.push_back("PDF parser emitted structural warnings; not proof of tampering.");
#ifdef _WIN32
  pdfPages(d,bytes,ocr.get(),net.get(),budget,documentSymbolCount,control);
#else
  throw std::runtime_error("PDF rasterization is supported on Windows only");
#endif
 }else if(jpeg||png||tiff){
  d.format=jpeg?"JPEG":png?"PNG":"TIFF";if(tiff)d.notes.push_back("Only first TIFF page analyzed.");
  // OpenCV extracts raster, not EXIF. Do not treat absence of metadata as clean.
  d.notes.push_back("Image metadata is not authenticated or fully parsed; JPEG reports only selected EXIF fields. Alpha and high bit depth are converted to 8-bit RGB.");
  if(jpeg){EngineResult quantization,exif;probe(bytes,&d.notes,&quantization,&exif);d.engine_results.push_back(std::move(quantization));d.engine_results.push_back(std::move(exif));d.engine_results.push_back(inspectJpegDctPeriodicity(bytes));}
  else probe(bytes,&d.notes);
  control.notify(0,1);page(d,decode(bytes),jpeg,ocr.get(),net.get(),budget,AnalysisBudget::previewEdge(1),0,documentSymbolCount,control);control.notify(1,1);
 }else throw std::runtime_error("Unsupported input format (use PDF, JPEG, PNG or TIFF)");
 control.checkpoint();return d;
}
std::string report(const Document& d,bool includeSensitiveBarcodePayload){
 std::ostringstream s;
 s<<"<!doctype html><html lang='fa' dir='rtl'><meta charset='utf-8'>"
    "<meta http-equiv='Content-Security-Policy' content=\"default-src 'none'; style-src 'unsafe-inline'\">"
    "<title>گزارش بررسی سندیار</title><style>"
    "body{font-family:Tahoma,'Segoe UI',sans-serif;max-width:1180px;margin:32px auto;padding:0 24px;line-height:1.85;color:#182230;background:#f3f6fa}"
    ".card{background:#fff;border:1px solid #dce2ea;border-radius:10px;padding:20px;margin:16px 0}"
    ".notice{border-right:4px solid #2563eb;background:#eef4ff;padding:12px 16px}"
    "h1,h2,h3{line-height:1.4}h1{font-size:28px}h2{font-size:21px;margin-top:30px}h3{font-size:17px}"
    "table{border-collapse:collapse;width:100%;background:#fff}td,th{border:1px solid #dce2ea;padding:9px;vertical-align:top;text-align:right}th{background:#edf2f7}"
    ".raw,code{font-family:Consolas,'Courier New',monospace;direction:ltr;text-align:left;overflow-wrap:anywhere}"
    ".raw{white-space:pre-wrap;background:#f6f8fb;padding:8px;border-radius:5px}pre{white-space:pre-wrap}.ocr{direction:rtl;text-align:right;unicode-bidi:plaintext}small{color:#4b5b6d}details{margin-top:12px}summary{cursor:pointer;color:#34465b}"
    ".caution{color:#39495b;background:#f5f7fa;padding:10px 12px;border-radius:5px}.muted{color:#4b5b6d}"
    "</style><main><h1>گزارش بررسی فنی سند</h1>"
    "<p class='notice'>این گزارش فقط نشانگرهای فنی و محدودیت آن‌ها را ثبت می‌کند. خروجی به‌تنهایی اصالت یا جعل را اثبات نمی‌کند و مقدار سیگنال‌ها احتمال نیست.</p>"
    "<section class='card'><h2>مشخصات ورودی</h2><p>قالب: <bdi dir='ltr'>"<<escape(d.format)<<"</bdi></p>"
    "<p>هش SHA-256 بایت‌های ورودی:</p><code class='raw'>"<<escape(d.hash)<<"</code></section>";

 auto writeNotes=[&](const std::vector<std::string>& notes){
  if(notes.empty())return;
  s<<"<ul>";
  for(const auto& note:notes){
   const auto localized=localizeNote(note);
   s<<"<li>"<<escape(localized);
   if(localized!=note)s<<" <details><summary>متن خام ثبت‌شده</summary><code class='raw'>"<<escape(note)<<"</code></details>";
   s<<"</li>";
  }
  s<<"</ul>";
 };

 if(!d.notes.empty()){
  s<<"<section class='card'><h2>یادداشت‌های سند</h2>";
  writeNotes(d.notes);
  s<<"</section>";
 }
 if(!d.engine_results.empty()){
  s<<"<h2>روش‌ها و خروجی فنی</h2>";
  for(const auto& e:d.engine_results){
   s<<"<section class='card'><h3>"<<escape(engineDisplayName(e.id))<<"</h3>"
    <<"<p>شناسه و نسخه: <code dir='ltr'>"<<escape(e.id)<<" v"<<escape(e.version)<<"</code></p>"
    <<"<p>خلاصه: "<<escape(engineSummary(e.id))<<"</p>"
    <<"<p>وضعیت: "<<escape(engineStatusLabel(e.status))<<"</p>"
    <<"<p class='muted'>زمان اجرا: <bdi dir='ltr'>"<<e.elapsed_ms<<" ms</bdi>";
   if(e.page_index)s<<" · صفحهٔ "<<(*e.page_index+1);
   s<<"</p>";
   if(e.raw_signal){
    s<<"<p>مقدار سیگنال خام (احتمال نیست): <bdi dir='ltr'>"<<std::setprecision(8)<<*e.raw_signal
     <<"</bdi></p><p class='muted'>"<<escape(e.signal_description)<<"</p>";
   }
   if(e.region){
    const auto explanation=describeFinding(*e.region);
    s<<"<div><b>شرح ناحیه:</b> "<<escape(explanation.explanation)<<"<p class='caution'>"
     <<escape(explanation.caution)<<"</p><p>مختصات: <bdi dir='ltr'>x="<<e.region->x<<", y="<<e.region->y
     <<", w="<<e.region->w<<", h="<<e.region->h<<"</bdi></p></div>";
   }
   if(!e.settings.empty()||!e.evidence.empty()||!e.limitations.empty()){
    s<<"<details><summary>تنظیمات، شواهد و محدودیت‌های خام موتور</summary>";
    if(!e.settings.empty()){s<<"<h4>تنظیمات ثبت‌شده</h4><ul>";for(const auto& [key,value]:e.settings)s<<"<li><code dir='ltr'>"<<escape(key)<<"</code>: <code class='raw'>"<<escape(value)<<"</code></li>";s<<"</ul>";}
    if(!e.evidence.empty()){s<<"<h4>شواهد فنی خام</h4><ul>";for(const auto& item:e.evidence)s<<"<li><code class='raw'>"<<escape(item)<<"</code></li>";s<<"</ul>";}
    if(!e.limitations.empty()){s<<"<h4>محدودیت‌های خام موتور</h4><ul>";for(const auto& item:e.limitations)s<<"<li dir='auto'>"<<escape(item)<<"</li>";s<<"</ul>";}
    s<<"</details>";
   }
   s<<"</section>";
  }
 }
 if(!d.barcode_payloads.empty()){
  s<<"<section class='card'><h2>دادهٔ QR/بارکد (پیش‌نمایش و هش)</h2>";
  if(!includeSensitiveBarcodePayload){
   s<<"<p class='notice'>برای حفظ حریم خصوصی، پیش‌نمایش متن و هش payload در این گزارش درج نشده است. هنگام ذخیرهٔ گزارش می‌توان نمایش آن‌ها را صریحاً فعال کرد.</p>";
  }else{
   s<<"<p class='notice'>این گزارش شامل پیش‌نمایش متن و هش کدهاست و ممکن است اطلاعات حساس داشته باشد. متن هر کد حداکثر تا ۲۰۴۸ بایت نمایش داده می‌شود.</p>";
   for(std::size_t i=0;i<d.barcode_payloads.size();++i){
    const auto& payload=d.barcode_payloads[i];
    s<<"<article><h3>کد "<<i+1<<" · صفحهٔ ";
    if(payload.page_index<d.pages.size())s<<payload.page_index+1;else s<<"نامشخص";
    s<<"</h3><p>قالب: <bdi dir='ltr'>"<<escape(payload.format)<<"</bdi> · اندازهٔ payload: <bdi dir='ltr'>"<<payload.byte_count<<"</bdi> بایت</p>";
    if(!payload.sha256.empty())s<<"<p>هش SHA-256 payload:</p><code class='raw'>"<<escape(payload.sha256)<<"</code>";
    else s<<"<p class='muted'>هش payload به‌دلیل عبور از سقف محاسبه ثبت نشده است.</p>";
    if(payload.preview.empty())s<<"<p class='muted'>متن قابل‌نمایشی از این کد استخراج نشد.</p>";
    else s<<"<pre dir='auto'>"<<escape(payload.preview)<<"</pre>";
    if(payload.truncated)s<<"<p class='muted'>پیش‌نمایش برای محدودکردن حجم بریده شده است.</p>";
    s<<"</article>";
   }
  }
  s<<"</section>";
 }
 for(size_t i=0;i<d.pages.size();++i){
  const auto& p=d.pages[i];
   const bool barcodeDecoded=std::any_of(p.notes.begin(),p.notes.end(),[](const auto& note){return note.rfind("ZXing QR/barcode symbol decoded",0)==0;});
  s<<"<section class='card'><h2>صفحهٔ "<<i+1<<"</h2><p>ابعاد: <bdi dir='ltr'>"<<p.width<<" × "<<p.height
   <<" px</bdi> · وضعیت: "<<(p.evaluable?"مقایسهٔ ناحیه‌ای انجام شد":barcodeDecoded?"کد QR/بارکد رمزگشایی شد؛ مقایسهٔ پیکسلی کافی نبود":"دادهٔ کافی برای مقایسهٔ ناحیه‌ای نبود")
   <<" · تعداد نشانگرها: "<<p.regions.size()<<"</p>";
  writeNotes(p.notes);
  s<<"<table><thead><tr><th>روش</th><th>مختصات</th><th>شرح فارسی</th><th>محدودیت</th><th>سیگنال خام</th></tr></thead><tbody>";
  for(const auto& r:p.regions){
   const auto explanation=describeFinding(r);
   s<<"<tr><td>"<<escape(explanation.title)<<"<br><small><code dir='ltr'>"<<escape(r.engine)<<"</code></small></td>"
    <<"<td><bdi dir='ltr'>x="<<r.x<<", y="<<r.y<<"<br>w="<<r.w<<", h="<<r.h<<"</bdi></td>"
    <<"<td>"<<escape(explanation.explanation)<<"</td><td>"<<escape(explanation.caution)<<"</td>"
    <<"<td>";
   if(r.engine=="zxing-barcode")s<<"برای رمزگشایی، امتیاز دستکاری محاسبه نمی‌شود.";
   else s<<"<bdi dir='ltr'>"<<std::setprecision(8)<<r.signal
    <<"</bdi><br><small>عدد خام و بی‌واحد؛ احتمال کالیبره‌شده نیست.</small>";
   s<<"</td></tr>";
  }
  s<<"</tbody></table>";
  if(i<d.ocr.size()&&!d.ocr[i].empty())s<<"<h3>متن استخراج‌شدهٔ OCR (نیازمند بازبینی)</h3><pre class='ocr' dir='auto'>"<<escape(d.ocr[i])<<"</pre>";
  s<<"</section>";
 }
 return s.str()+"</main></html>";
}
void saveReport(const fs::path& p,const std::string& content){
 // Publish only a fully written report, using a same-directory exclusive temporary
 // file and an atomic no-replace operation. No check-then-truncate race.
 if(p.filename().empty())throw std::runtime_error("Invalid report path");
 std::array<unsigned char,16> random{};
 if(RAND_bytes(random.data(),static_cast<int>(random.size()))!=1)throw std::runtime_error("Report temporary name generation failed");
 std::string suffix=".sanadyar-";
 constexpr char hex[]="0123456789abcdef";
 for(auto c:random){suffix+=hex[c>>4];suffix+=hex[c&15];}
 auto tmp=p.parent_path()/fs::path(suffix+".tmp");
#ifdef _WIN32
 HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot create exclusive report temporary file");
 try{
  size_t offset=0;
  while(offset<content.size()){
   DWORD written=0;
   const auto count=static_cast<DWORD>(std::min<size_t>(content.size()-offset,1024*1024));
   if(!WriteFile(file,content.data()+offset,count,&written,nullptr)||written!=count)throw std::runtime_error("Report write failed");
   offset+=written;
  }
  if(!FlushFileBuffers(file))throw std::runtime_error("Report flush failed");
  const BOOL closed=CloseHandle(file);file=INVALID_HANDLE_VALUE;
  if(!closed)throw std::runtime_error("Report close failed");
  // MOVEFILE_REPLACE_EXISTING deliberately absent.
  if(!MoveFileExW(tmp.c_str(),p.c_str(),MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Cannot publish report; destination may already exist");
 }catch(...){
  if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
  DeleteFileW(tmp.c_str());throw;
 }
#else
 int fd=::open(tmp.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);
 if(fd<0)throw std::runtime_error("Cannot create exclusive report temporary file");
 try{
  size_t offset=0;
  while(offset<content.size()){
   const auto count=std::min<size_t>(content.size()-offset,1024*1024);
   const auto n=::write(fd,content.data()+offset,count);
   if(n<0&&errno==EINTR)continue;
   if(n<=0)throw std::runtime_error("Report write failed");
   offset+=static_cast<size_t>(n);
  }
  if(::fsync(fd)!=0)throw std::runtime_error("Report flush failed");
  const int closed=::close(fd);fd=-1;
  if(closed!=0)throw std::runtime_error("Report close failed");
  // link fails if any destination entry exists, including a dangling symlink.
  if(::link(tmp.c_str(),p.c_str())!=0)throw std::runtime_error("Cannot publish report; destination may already exist");
 }catch(...){
  if(fd>=0)::close(fd);
  ::unlink(tmp.c_str());throw;
 }
 // A cleanup failure cannot undo a successfully published report.
 ::unlink(tmp.c_str());
#endif
}
}

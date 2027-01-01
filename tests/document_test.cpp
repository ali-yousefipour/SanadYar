#include "document.hpp"
#include "group_analysis.hpp"
#include "jpeg_dct.hpp"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>
#include <filesystem>
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>
#include <cstdint>
#include <atomic>
#include <barrier>
#include <thread>
#include <iterator>
#ifdef _WIN32
#include <winrt/base.h>
#include "worker_windows.hpp"
#endif
#define CHECK(x) do {if(!(x)){std::cerr<<"CHECK failed at "<<__FILE__<<":"<<__LINE__<<": " #x <<'\n';throw std::runtime_error(#x);}}while(false)
int main(){
 try {
#ifdef _WIN32
 winrt::init_apartment();
#endif
 namespace fs=std::filesystem;
 auto base=fs::current_path()/"sanadyar-test-fixtures";
 fs::create_directories(base);
 auto p=base/"sample.png";
 cv::Mat im(320,320,CV_8UC3,cv::Scalar(230,230,230));CHECK(cv::imwrite(p.string(),im));
 auto d=sy::inspect(p);CHECK(d.hash.size()==64);CHECK(d.format=="PNG");CHECK(d.pages.size()==1);CHECK(d.pages[0].regions.empty());
 CHECK(d.engine_results.size()==1&&d.engine_results[0].id=="zxing-barcode-reader");
 auto hash=d.hash;auto report=sy::report(d);CHECK(report.find(hash)!=std::string::npos);CHECK(report.find("گزارش بررسی فنی سند")!=std::string::npos);
 auto output=base/"report.html";fs::remove(output);sy::saveReport(output,report);CHECK(fs::file_size(output)==report.size());
 bool refused=false;try{sy::saveReport(p,report);}catch(...){refused=true;}CHECK(refused);CHECK(sy::inspect(p).hash==hash);
 // A generated QR fixture checks offline decoding, raster provenance, and HTML escaping.
 const std::string qrPayload="https://example.test/?q=<script>alert(1)</script>";
 cv::Mat qr;auto qrEncoder=cv::QRCodeEncoder::create();CHECK(!qrEncoder.empty());qrEncoder->encode(qrPayload,qr);CHECK(!qr.empty());
 cv::Mat scaledQr,framedQr,qrColor,qrCanvas(420,420,CV_8UC3,cv::Scalar(255,255,255));
 cv::resize(qr,scaledQr,cv::Size(qr.cols*5,qr.rows*5),0,0,cv::INTER_NEAREST);
 cv::copyMakeBorder(scaledQr,framedQr,24,24,24,24,cv::BORDER_CONSTANT,cv::Scalar(255));
 cv::cvtColor(framedQr,qrColor,cv::COLOR_GRAY2BGR);CHECK(qrColor.cols<qrCanvas.cols&&qrColor.rows<qrCanvas.rows);
 const int qrLeft=(qrCanvas.cols-qrColor.cols)/2,qrTop=(qrCanvas.rows-qrColor.rows)/2;
 qrColor.copyTo(qrCanvas(cv::Rect(qrLeft,qrTop,qrColor.cols,qrColor.rows)));
 auto qrPath=base/"synthetic-qr.png";CHECK(cv::imwrite(qrPath.string(),qrCanvas));
 auto qrDocument=sy::inspect(qrPath);
 const auto qrEngine=std::find_if(qrDocument.engine_results.begin(),qrDocument.engine_results.end(),[](const auto& result){return result.id=="zxing-barcode-reader";});
 CHECK(qrEngine!=qrDocument.engine_results.end()&&qrEngine->status==sy::EngineStatus::analyzed&&qrEngine->page_index==0&&!qrEngine->raw_signal&&qrEngine->signal_description.empty());
 CHECK(std::none_of(qrEngine->evidence.begin(),qrEngine->evidence.end(),[](const auto& item){return item.find("payload-sha256=")!=std::string::npos;}));
 const auto qrRegion=std::find_if(qrDocument.pages[0].regions.begin(),qrDocument.pages[0].regions.end(),[](const auto& region){return region.engine=="zxing-barcode";});
 CHECK(qrRegion!=qrDocument.pages[0].regions.end()&&qrRegion->signal==0.0&&qrRegion->x>=qrLeft&&qrRegion->x<qrLeft+qrColor.cols);
 CHECK(qrDocument.barcode_payloads.size()==1);
 CHECK(qrDocument.barcode_payloads[0].format.find("QR")!=std::string::npos);
 CHECK(qrDocument.barcode_payloads[0].preview.find("https://example.test/")!=std::string::npos);
 CHECK(std::none_of(qrDocument.pages[0].notes.begin(),qrDocument.pages[0].notes.end(),[](const auto& note){return note.find("https://example.test/")!=std::string::npos;}));
 const auto qrHtml=sy::report(qrDocument);
 CHECK(qrHtml.find("https://example.test/")==std::string::npos&&qrHtml.find("<script>alert(1)</script>")==std::string::npos);
 CHECK(qrHtml.find("پیش‌نمایش متن و هش payload در این گزارش درج نشده")!=std::string::npos);
 CHECK(qrHtml.find(qrDocument.barcode_payloads[0].sha256)==std::string::npos);
 const auto qrHtmlIncluded=sy::report(qrDocument,true);
 CHECK(qrHtmlIncluded.find("https://example.test/")!=std::string::npos);
 CHECK(qrHtmlIncluded.find(qrDocument.barcode_payloads[0].sha256)!=std::string::npos);
 CHECK(qrHtmlIncluded.find("<script>alert(1)</script>")==std::string::npos&&qrHtmlIncluded.find("&lt;script&gt;")!=std::string::npos);
 CHECK(qrHtmlIncluded.find("ممکن است اطلاعات حساس داشته باشد")!=std::string::npos);
 CHECK(qrHtmlIncluded.find("کد QR/بارکد رمزگشایی شد")!=std::string::npos&&qrHtmlIncluded.find("امتیاز دستکاری محاسبه نمی‌شود")!=std::string::npos);
#ifdef _WIN32
 auto isolatedQr=sy::inspectIsolated(qrPath);CHECK(isolatedQr.hash==qrDocument.hash&&isolatedQr.pages[0].regions.size()==qrDocument.pages[0].regions.size());
 CHECK(isolatedQr.engine_results.size()==1&&isolatedQr.engine_results[0].evidence==qrEngine->evidence);
 CHECK(isolatedQr.barcode_payloads.size()==qrDocument.barcode_payloads.size()&&isolatedQr.barcode_payloads[0].preview==qrDocument.barcode_payloads[0].preview);
#endif
 // Exercise filesystem Unicode paths without relying on OpenCV narrow filename APIs.
 auto unicode=base/fs::path(u8"سند فارسی");
 fs::create_directories(unicode);
 auto unicodeInput=unicode/fs::path(u8"تصویر آزمایشی.png");
 std::vector<unsigned char> encoded;CHECK(cv::imencode(".png",im,encoded));
 {std::ofstream f(unicodeInput,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(encoded.data()),static_cast<std::streamsize>(encoded.size()))));}
 std::vector<std::pair<unsigned,unsigned>> imageProgress;
 sy::AnalysisControl imageControl{{},[&](unsigned n,unsigned total){imageProgress.emplace_back(n,total);}};
 auto ud=sy::inspect(unicodeInput,{},{},imageControl);CHECK(ud.hash==sy::sha256(encoded));CHECK(ud.pages.size()==1);
 CHECK(imageProgress.size()==2&&imageProgress[0].first==0&&imageProgress[1].first==1&&imageProgress[1].second==1);
#ifdef _WIN32
 auto isolated=sy::inspectIsolated(unicodeInput);CHECK(isolated.hash==ud.hash);CHECK(isolated.pages.size()==ud.pages.size());
 CHECK(isolated.previews.size()==ud.previews.size()&&isolated.previews[0].rgb==ud.previews[0].rgb);
 auto relativeInput=fs::relative(unicodeInput,fs::current_path());
 auto relativeIsolated=sy::inspectIsolated(relativeInput);CHECK(relativeIsolated.hash==ud.hash);
 std::stop_source workerStop;
 sy::AnalysisControl workerControl{workerStop.get_token(),[&](unsigned completed,unsigned){if(completed==0)workerStop.request_stop();}};
 bool workerCancelled=false;
 try{(void)sy::inspectIsolated(unicodeInput,{},{},workerControl);}catch(const sy::AnalysisCancelled&){workerCancelled=true;}
 CHECK(workerCancelled);
#endif
 std::stop_source preCancelled;preCancelled.request_stop();
 bool cancelled=false;
 try{sy::inspect(base/"nonexistent.png",{},{},sy::AnalysisControl{preCancelled.get_token(),{}});}catch(const sy::AnalysisCancelled&){cancelled=true;}CHECK(cancelled);
 cv::Mat narrow(12000,1,CV_8UC3,cv::Scalar(230,230,230));
 auto narrowPath=base/"narrow.png";CHECK(cv::imwrite(narrowPath.string(),narrow));
 auto narrowDoc=sy::inspect(narrowPath);CHECK(narrowDoc.previews[0].w==1&&narrowDoc.previews[0].h==2048);
 auto unicodeReport=unicode/fs::path(u8"گزارش.html");fs::remove(unicodeReport);
 sy::saveReport(unicodeReport,sy::report(ud));CHECK(fs::file_size(unicodeReport)>0);
 CHECK(sy::inspect(unicodeInput).hash==ud.hash);
 refused=false;try{sy::saveReport(unicodeReport,"replacement");}catch(...){refused=true;}CHECK(refused);
 // Modify IHDR dimensions to a huge value: rejection must occur before decode.
 auto huge=encoded;CHECK(huge.size()>=24);huge[16]=0x7f;huge[17]=0xff;huge[18]=0xff;huge[19]=0xff;
 auto hugePath=base/"oversized.png";
 {std::ofstream f(hugePath,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(huge.data()),static_cast<std::streamsize>(huge.size()))));}
 refused=false;try{sy::inspect(hugePath);}catch(const std::runtime_error& e){refused=std::string(e.what()).find("dimensions exceed")!=std::string::npos;}CHECK(refused);
 // Concurrent publishers must never truncate or replace one another's report.
 auto contested=unicode/fs::path(u8"گزارش همزمان.html");fs::remove(contested);
 const std::string payloadA(1024*1024,'A'),payloadB(1024*1024,'B');
 std::barrier start(2);std::atomic<int> successes{0};
 auto publish=[&](const std::string& payload){start.arrive_and_wait();try{sy::saveReport(contested,payload);++successes;}catch(const std::runtime_error&){}};
 std::thread first([&]{publish(payloadA);}),second([&]{publish(payloadB);});
 first.join();second.join();CHECK(successes==1);
 std::ifstream published(contested,std::ios::binary);std::string actual((std::istreambuf_iterator<char>(published)),std::istreambuf_iterator<char>());
 CHECK(actual==payloadA||actual==payloadB);published.close();
 auto occupied=unicode/"existing-directory";fs::create_directory(occupied);
 refused=false;try{sy::saveReport(occupied,"replacement");}catch(const std::runtime_error&){refused=true;}CHECK(refused);CHECK(fs::is_directory(occupied));
 for(const auto& entry:fs::directory_iterator(unicode))CHECK(!entry.path().filename().u8string().starts_with(u8".sanadyar-"));
 auto j=base/"sample.jpg";CHECK(cv::imwrite(j.string(),im));auto jd=sy::inspect(j);CHECK(jd.format=="JPEG");
 CHECK(jd.engine_results.size()==4);const auto& quant=jd.engine_results[0];const auto& exifMissing=jd.engine_results[1];const auto& dctPeriodicity=jd.engine_results[2];
 CHECK(quant.id=="jpeg-quantization-tables"&&quant.version=="1.0");CHECK(quant.status==sy::EngineStatus::analyzed);
 CHECK(exifMissing.id=="jpeg-exif-metadata"&&exifMissing.status==sy::EngineStatus::insufficient_input);
 CHECK(dctPeriodicity.id=="jpeg-dct-histogram-periodicity"&&dctPeriodicity.status==sy::EngineStatus::insufficient_input&&!dctPeriodicity.raw_signal);
 CHECK(!quant.evidence.empty()&&std::any_of(quant.evidence.begin(),quant.evidence.end(),[](const auto& item){return item.rfind("DQT id=",0)==0;}));
 CHECK(!quant.limitations.empty()&&quant.settings.size()==3);auto jpegReport=sy::report(jd);CHECK(jpegReport.find("zigzag-values=")!=std::string::npos);CHECK(jpegReport.find("جدول‌های کوانتیزه‌سازی JPEG")!=std::string::npos);
 sy::Document localizedDocument;sy::Page localizedPage;localizedPage.width=320;localizedPage.height=320;localizedPage.evaluable=true;localizedPage.regions.push_back({64,96,32,32,"exact-copy",1.0});localizedDocument.pages.push_back(localizedPage);
 auto localizedReport=sy::report(localizedDocument);CHECK(localizedReport.find("بلوک پیکسلی تکراری")!=std::string::npos);CHECK(localizedReport.find("جدول‌ها، متن چاپی")!=std::string::npos);CHECK(localizedReport.find("احتمال کالیبره‌شده نیست")!=std::string::npos);
#ifdef _WIN32
 auto isolatedJpeg=sy::inspectIsolated(j);CHECK(isolatedJpeg.engine_results.size()==4);
 CHECK(isolatedJpeg.engine_results[0].evidence==quant.evidence&&isolatedJpeg.engine_results[0].settings==quant.settings);
 CHECK(isolatedJpeg.engine_results[1].evidence==exifMissing.evidence&&isolatedJpeg.engine_results[1].status==exifMissing.status);
 CHECK(isolatedJpeg.engine_results[2].evidence==dctPeriodicity.evidence&&isolatedJpeg.engine_results[2].status==dctPeriodicity.status);
#endif
 std::vector<unsigned char> jpegBytes;{std::ifstream f(j,std::ios::binary);jpegBytes.assign(std::istreambuf_iterator<char>(f),{});}
 CHECK(jd.hash==sy::sha256(jpegBytes));
 const std::array<unsigned char,2> truncatedJpeg{0xff,0xd8};
 auto truncatedDct=sy::inspectJpegDctPeriodicity(truncatedJpeg);
 CHECK(truncatedDct.status==sy::EngineStatus::insufficient_input&&!truncatedDct.raw_signal);
 CHECK(std::any_of(truncatedDct.evidence.begin(),truncatedDct.evidence.end(),[](const auto& item){return item.find("DCT coefficient parsing incomplete:")!=std::string::npos;}));
 // Reject an oversized JPEG raster after reading only its header and before coefficient arrays are allocated.
 auto oversizedJpeg=jpegBytes;bool oversizedSofFound=false;
 for(size_t offset=2;offset+9<oversizedJpeg.size();){
  if(oversizedJpeg[offset]!=0xff){++offset;continue;}
  while(offset<oversizedJpeg.size()&&oversizedJpeg[offset]==0xff)++offset;
  if(offset>=oversizedJpeg.size())break;
  const unsigned marker=oversizedJpeg[offset++];
  if(marker==0xda||marker==0xd9)break;
  if(marker==0xd8||marker==0x01||(marker>=0xd0&&marker<=0xd7))continue;
  if(offset+1>=oversizedJpeg.size())break;
  const size_t segmentLength=(size_t(oversizedJpeg[offset])<<8)|oversizedJpeg[offset+1];
  if(segmentLength<2||segmentLength>oversizedJpeg.size()-offset)break;
  const bool sof=(marker>=0xc0&&marker<=0xc3)||(marker>=0xc5&&marker<=0xc7)||
                 (marker>=0xc9&&marker<=0xcb)||(marker>=0xcd&&marker<=0xcf);
  if(sof&&segmentLength>=7){
   const size_t widthOffset=offset+5;
   oversizedJpeg[widthOffset]=0x2e;oversizedJpeg[widthOffset+1]=0xe1; // 12001 px
   oversizedSofFound=true;break;
  }
  offset+=segmentLength;
 }
 CHECK(oversizedSofFound);
 auto oversizedDct=sy::inspectJpegDctPeriodicity(oversizedJpeg);
 CHECK(oversizedDct.status==sy::EngineStatus::insufficient_input&&!oversizedDct.raw_signal);
 CHECK(std::any_of(oversizedDct.evidence.begin(),oversizedDct.evidence.end(),[](const auto& item){return item.find("dimensions exceed")!=std::string::npos;}));
 const std::array<unsigned char,2> dqtMarker{0xff,0xdb};auto dqt=std::search(jpegBytes.begin(),jpegBytes.end(),dqtMarker.begin(),dqtMarker.end());CHECK(dqt!=jpegBytes.end());
 const auto firstTableInfo=jpegBytes[static_cast<size_t>(dqt-jpegBytes.begin())+4];const unsigned firstPrecision=firstTableInfo>>4,firstTableId=firstTableInfo&15;CHECK(firstPrecision<=1&&firstTableId<=3);
 std::string expectedValues;size_t quantOffset=static_cast<size_t>(dqt-jpegBytes.begin())+5;
 for(size_t k=0;k<64;++k){if(k)expectedValues+=",";unsigned value=firstPrecision?((unsigned(jpegBytes[quantOffset])<<8)|jpegBytes[quantOffset+1]):jpegBytes[quantOffset];quantOffset+=firstPrecision?2:1;expectedValues+=std::to_string(value);}
 const std::string expectedValuesField="zigzag-values="+expectedValues;
 CHECK(std::any_of(quant.evidence.begin(),quant.evidence.end(),[&](const auto& item){return item.find("DQT id="+std::to_string(firstTableId)+" precision="+(firstPrecision?"16":"8")+"-bit ") == 0&&item.find(expectedValuesField)!=std::string::npos;}));
 // High-frequency synthetic texture supplies a positive coefficient-sampling fixture.
 cv::Mat textured(512,512,CV_8UC3);
 for(int y=0;y<textured.rows;++y)for(int x=0;x<textured.cols;++x){
  const unsigned value=(unsigned(x)*37u+unsigned(y)*73u+(unsigned(x)*unsigned(y)*17u)%251u)&255u;
  textured.at<cv::Vec3b>(y,x)=cv::Vec3b(static_cast<unsigned char>(value),static_cast<unsigned char>((value*3u+unsigned(x)*11u)&255u),static_cast<unsigned char>((value*7u+unsigned(y)*19u)&255u));
 }
 std::vector<unsigned char> firstCompression;CHECK(cv::imencode(".jpg",textured,firstCompression,{cv::IMWRITE_JPEG_QUALITY,75}));
 auto singleDctPath=base/"dct-single.jpg";{std::ofstream f(singleDctPath,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(firstCompression.data()),static_cast<std::streamsize>(firstCompression.size()))));}
 auto singleDctDoc=sy::inspect(singleDctPath);CHECK(singleDctDoc.engine_results.size()==4);
 CHECK(singleDctDoc.engine_results[2].id=="jpeg-dct-histogram-periodicity"&&singleDctDoc.engine_results[2].status==sy::EngineStatus::analyzed&&singleDctDoc.engine_results[2].raw_signal.has_value());
 auto decodedCompression=cv::imdecode(firstCompression,cv::IMREAD_COLOR);CHECK(!decodedCompression.empty());
 std::vector<unsigned char> secondCompression;CHECK(cv::imencode(".jpg",decodedCompression,secondCompression,{cv::IMWRITE_JPEG_QUALITY,95}));
 auto doubleDctPath=base/"dct-double.jpg";{std::ofstream f(doubleDctPath,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(secondCompression.data()),static_cast<std::streamsize>(secondCompression.size()))));}
 auto doubleDctDoc=sy::inspect(doubleDctPath);CHECK(doubleDctDoc.engine_results.size()==4);
 CHECK(doubleDctDoc.engine_results[2].id=="jpeg-dct-histogram-periodicity"&&doubleDctDoc.engine_results[2].status==sy::EngineStatus::analyzed&&doubleDctDoc.engine_results[2].raw_signal.has_value());
 auto invalidJpeg=jpegBytes;const auto markerOffset=static_cast<size_t>(dqt-jpegBytes.begin());CHECK(markerOffset+6<invalidJpeg.size());
 invalidJpeg[markerOffset+5]=0;auto badJpeg=base/"zero-quantization.jpg";
 {std::ofstream f(badJpeg,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(invalidJpeg.data()),static_cast<std::streamsize>(invalidJpeg.size()))));}
 refused=false;try{(void)sy::inspect(badJpeg);}catch(const std::runtime_error& e){refused=std::string(e.what()).find("Zero JPEG quantization value")!=std::string::npos;}CHECK(refused);
 auto makeExifJpeg=[&](bool little){
  std::vector<unsigned char> tiff{static_cast<unsigned char>(little?'I':'M'),static_cast<unsigned char>(little?'I':'M')};
  auto append16=[&](std::uint16_t value){if(little){tiff.push_back(value&255);tiff.push_back(value>>8);}else{tiff.push_back(value>>8);tiff.push_back(value&255);}};
  auto append32=[&](std::uint32_t value){if(little){for(unsigned n=0;n<4;++n)tiff.push_back((value>>(8*n))&255);}else{for(int n=3;n>=0;--n)tiff.push_back((value>>(8*n))&255);}};
  auto ascii=[](std::string value){value.push_back('\0');return value;};
  const std::string make=ascii("Acme"),model=ascii("Model-X"),software=ascii("Editor"),date=ascii("2024:01:02 03:04:05"),original=ascii("2023:12:31 23:59:59"),digitized=ascii("2023:12:30 23:59:58");
  append16(42);append32(8);append16(9);
  const std::uint32_t stringsOffset=8+2+9*12+4;
  const std::uint32_t exifOffset=stringsOffset+static_cast<std::uint32_t>(make.size()+model.size()+software.size()+date.size());
  const std::uint32_t exifDataOffset=exifOffset+30;
  const std::uint32_t gpsOffset=exifDataOffset+static_cast<std::uint32_t>(original.size()+digitized.size());
  const std::uint32_t gpsDataOffset=gpsOffset+30;
  auto entry=[&](std::uint16_t tag,std::uint16_t type,std::uint32_t count,std::uint32_t value){append16(tag);append16(type);append32(count);append32(value);};
  entry(0x0100,4,1,1600);entry(0x0101,4,1,1200);
  entry(0x010f,2,static_cast<std::uint32_t>(make.size()),stringsOffset);
  entry(0x0110,2,static_cast<std::uint32_t>(model.size()),stringsOffset+static_cast<std::uint32_t>(make.size()));
  entry(0x0112,3,1,little?6u:(6u<<16));
  entry(0x0131,2,static_cast<std::uint32_t>(software.size()),stringsOffset+static_cast<std::uint32_t>(make.size()+model.size()));
  entry(0x0132,2,static_cast<std::uint32_t>(date.size()),stringsOffset+static_cast<std::uint32_t>(make.size()+model.size()+software.size()));
  entry(0x8769,4,1,exifOffset);entry(0x8825,4,1,gpsOffset);append32(0);
  for(const auto* value:{&make,&model,&software,&date})tiff.insert(tiff.end(),value->begin(),value->end());
  append16(2);entry(0x9003,2,static_cast<std::uint32_t>(original.size()),exifDataOffset);entry(0x9004,2,static_cast<std::uint32_t>(digitized.size()),exifDataOffset+static_cast<std::uint32_t>(original.size()));append32(0);
  tiff.insert(tiff.end(),original.begin(),original.end());tiff.insert(tiff.end(),digitized.begin(),digitized.end());
  append16(2);entry(0x0001,2,2,little?0x4eu:(0x4eu<<24));entry(0x0002,5,3,gpsDataOffset);append32(0);
  for(std::uint32_t coordinate:{12u,34u,56u}){append32(coordinate);append32(1);}
  std::vector<unsigned char> payload{'E','x','i','f',0,0};payload.insert(payload.end(),tiff.begin(),tiff.end());
  const auto segmentLength=static_cast<std::uint16_t>(payload.size()+2);std::vector<unsigned char> jpeg{0xff,0xd8,0xff,0xe1,static_cast<unsigned char>(segmentLength>>8),static_cast<unsigned char>(segmentLength&255)};
  jpeg.insert(jpeg.end(),payload.begin(),payload.end());jpeg.insert(jpeg.end(),jpegBytes.begin()+2,jpegBytes.end());return jpeg;
 };
 auto littleExifBytes=makeExifJpeg(true);auto littleExifPath=base/"exif-little.jpg";
 {std::ofstream f(littleExifPath,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(littleExifBytes.data()),static_cast<std::streamsize>(littleExifBytes.size()))));}
 auto littleExifDoc=sy::inspect(littleExifPath);CHECK(littleExifDoc.hash==sy::sha256(littleExifBytes));CHECK(littleExifDoc.engine_results.size()==4);
 const auto& exifResult=littleExifDoc.engine_results[1];CHECK(exifResult.id=="jpeg-exif-metadata"&&exifResult.status==sy::EngineStatus::analyzed);
 auto hasExifEvidence=[&](std::string_view expected){return std::any_of(exifResult.evidence.begin(),exifResult.evidence.end(),[&](const auto& item){return item.find(expected)!=std::string::npos;});};
 CHECK(hasExifEvidence("Make=Acme")&&hasExifEvidence("Model=Model-X")&&hasExifEvidence("Software=Editor"));
 CHECK(hasExifEvidence("ImageWidth=1600")&&hasExifEvidence("ImageLength=1200")&&hasExifEvidence("Orientation=6"));
 CHECK(hasExifEvidence("DateTime=2024:01:02 03:04:05")&&hasExifEvidence("DateTimeOriginal=2023:12:31 23:59:59")&&hasExifEvidence("DateTimeDigitized=2023:12:30 23:59:58"));
 const bool gpsPointerOnly=std::any_of(exifResult.evidence.begin(),exifResult.evidence.end(),[](const auto& item){return item.find("GPS IFD pointer present at byte=")!=std::string::npos&&item.find("coordinates were not extracted")!=std::string::npos;});
 CHECK(hasExifEvidence("date/time strings differ")&&gpsPointerOnly&&!hasExifEvidence("GPSLatitude="));
 CHECK(hasExifEvidence("header-byte-offset=12"));
 CHECK(std::any_of(exifResult.evidence.begin(),exifResult.evidence.end(),[](const auto& item){return item.find("Make=Acme")!=std::string::npos&&item.find("entry-byte-offset=46")!=std::string::npos&&item.find("value-byte-offset=134")!=std::string::npos;}));
 CHECK(std::any_of(exifResult.evidence.begin(),exifResult.evidence.end(),[](const auto& item){return item.find("Orientation=6")!=std::string::npos&&item.find("entry-byte-offset=70")!=std::string::npos&&item.find("value-byte-offset=78")!=std::string::npos;}));
 CHECK(sy::report(littleExifDoc).find("jpeg-exif-metadata v1.0")!=std::string::npos);
#ifdef _WIN32
 auto isolatedExif=sy::inspectIsolated(littleExifPath);CHECK(isolatedExif.engine_results.size()==4);
 CHECK(isolatedExif.engine_results[1].evidence==exifResult.evidence&&isolatedExif.engine_results[1].status==exifResult.status);
#endif
 auto bigExifBytes=makeExifJpeg(false);auto bigExifPath=base/"exif-big.jpg";
 {std::ofstream f(bigExifPath,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(bigExifBytes.data()),static_cast<std::streamsize>(bigExifBytes.size()))));}
 auto bigExifDoc=sy::inspect(bigExifPath);CHECK(bigExifDoc.engine_results[1].status==sy::EngineStatus::analyzed);
 CHECK(std::any_of(bigExifDoc.engine_results[1].evidence.begin(),bigExifDoc.engine_results[1].evidence.end(),[](const auto& item){return item.find("Make=Acme")!=std::string::npos&&item.find("entry-byte-offset=46")!=std::string::npos&&item.find("value-byte-offset=134")!=std::string::npos;}));
 CHECK(std::any_of(bigExifDoc.engine_results[1].evidence.begin(),bigExifDoc.engine_results[1].evidence.end(),[](const auto& item){return item.find("Orientation=6")!=std::string::npos&&item.find("entry-byte-offset=70")!=std::string::npos&&item.find("value-byte-offset=78")!=std::string::npos;}));
 auto duplicateExifPath=base/"copy-of-exif.jpg";fs::copy_file(littleExifPath,duplicateExifPath);
 auto group=sy::compareGroup({littleExifPath,bigExifPath,duplicateExifPath});
 CHECK(group.images.size()==3&&group.images[0].hash==littleExifDoc.hash&&group.images[1].hash==bigExifDoc.hash);
 CHECK(group.images[0].filename==littleExifPath.filename().string()&&group.images[0].filename.find(base.string())==std::string::npos);
 CHECK(std::any_of(group.images[0].metadata.begin(),group.images[0].metadata.end(),[](const auto& field){return field.first=="Make"&&field.second=="Acme";}));
 CHECK(group.images[0].difference_hash.has_value()&&group.images[1].difference_hash==group.images[0].difference_hash);
 CHECK(!group.images[0].jpeg_quantization.empty());
 auto groupHtml=sy::groupReport(group);CHECK(groupHtml.find("تفسیر کارشناسی لازم است")!=std::string::npos);
 CHECK(groupHtml.find("SHA-256 برابر")!=std::string::npos&&groupHtml.find("GPS را استخراج")!=std::string::npos);
 CHECK(groupHtml.find(base.string())==std::string::npos&&groupHtml.find("GPSLatitude=")==std::string::npos);
 refused=false;try{(void)sy::compareGroup({littleExifPath});}catch(const std::runtime_error&){refused=true;}CHECK(refused);
 std::vector<fs::path> tooMany(33,littleExifPath);refused=false;try{(void)sy::compareGroup(tooMany);}catch(const std::runtime_error&){refused=true;}CHECK(refused);
 auto groupOutput=base/"group-report.html";sy::saveReport(groupOutput,groupHtml);CHECK(fs::file_size(groupOutput)==groupHtml.size());
 auto malformedExifBytes=littleExifBytes;malformedExifBytes[16]=0xf8;malformedExifBytes[17]=0xff;malformedExifBytes[18]=0xff;malformedExifBytes[19]=0xff;
 auto malformedExifPath=base/"exif-malformed.jpg";{std::ofstream f(malformedExifPath,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(malformedExifBytes.data()),static_cast<std::streamsize>(malformedExifBytes.size()))));}
 auto malformedExif=sy::inspect(malformedExifPath);CHECK(malformedExif.engine_results[1].status==sy::EngineStatus::insufficient_input);
 CHECK(std::any_of(malformedExif.engine_results[1].limitations.begin(),malformedExif.engine_results[1].limitations.end(),[](const auto& item){return item.find("malformed")!=std::string::npos;}));
 auto bad=base/"bad.pdf";{std::ofstream f(bad);f<<"%PDF-invalid";}refused=false;try{sy::inspect(bad);}catch(...){refused=true;}CHECK(refused);
#ifdef _WIN32
 // Build a valid two-page PDF fixture with distinct page sizes and calculated xref offsets.
 std::string pdf="%PDF-1.4\n";std::vector<size_t> offsets{0};
 std::vector<std::string> obj={"<< /Type /Catalog /Pages 2 0 R >>","<< /Type /Pages /Kids [3 0 R 5 0 R] /Count 2 >>","<< /Type /Page /Parent 2 0 R /MediaBox [0 0 300 400] /Resources << >> /Contents 4 0 R >>","<< /Length 0 >>\nstream\n\nendstream","<< /Type /Page /Parent 2 0 R /MediaBox [0 0 400 300] /Resources << >> /Contents 4 0 R >>"};
 for(size_t k=0;k<obj.size();++k){offsets.push_back(pdf.size());pdf+=std::to_string(k+1)+" 0 obj\n"+obj[k]+"\nendobj\n";}
 auto xref=pdf.size();pdf+="xref\n0 "+std::to_string(offsets.size())+"\n0000000000 65535 f \n";for(size_t k=1;k<offsets.size();++k){auto n=std::to_string(offsets[k]);pdf+=std::string(10-n.size(),'0')+n+" 00000 n \n";}
 pdf+="trailer\n<< /Size "+std::to_string(offsets.size())+" /Root 1 0 R >>\nstartxref\n"+std::to_string(xref)+"\n%%EOF\n";
 auto valid=unicode/fs::path(u8"سند دو صفحه.pdf");{std::ofstream f(valid,std::ios::binary);f<<pdf;}auto pd=sy::inspect(valid);CHECK(pd.pages.size()==2);CHECK(pd.format=="PDF");CHECK(pd.previews.size()==2);CHECK(pd.ocr.size()==2);CHECK(pd.pages[0].height>pd.pages[0].width);CHECK(pd.pages[1].width>pd.pages[1].height);CHECK(pd.hash==sy::sha256(std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(pdf.data()),pdf.size())));std::stop_source stopPdf;std::vector<unsigned> completed;
 sy::AnalysisControl pdfControl{stopPdf.get_token(),[&](unsigned n,unsigned total){CHECK(total==2);completed.push_back(n);if(n==1)stopPdf.request_stop();}};
 cancelled=false;try{sy::inspect(valid,{},{},pdfControl);}catch(const sy::AnalysisCancelled&){cancelled=true;}
 CHECK(cancelled&&completed.size()==2&&completed[0]==0&&completed[1]==1);
 CHECK(sy::inspect(valid).hash==pd.hash);
 fs::copy_file(qrPath,fs::current_path()/"cli-smoke-qr.png",fs::copy_options::overwrite_existing);
 winrt::uninit_apartment();
#endif
 fs::remove_all(base);std::cout<<"document integration checks passed\n";
 } catch(const std::exception& error) {
  std::cerr<<"document integration failure: "<<error.what()<<'\n';
  return 1;
 } catch(...) {
  std::cerr<<"document integration failure: unknown exception\n";
  return 1;
 }
}

#include "document.hpp"
#include <opencv2/imgcodecs.hpp>
#include <filesystem>
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>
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
#define CHECK(x) do {if(!(x))throw std::runtime_error(#x);}while(false)
int main(){
#ifdef _WIN32
 winrt::init_apartment();
#endif
 namespace fs=std::filesystem;
 auto base=fs::current_path()/"sanadyar-test-fixtures";
 fs::create_directories(base);
 auto p=base/"sample.png";
 cv::Mat im(320,320,CV_8UC3,cv::Scalar(230,230,230));CHECK(cv::imwrite(p.string(),im));
 auto d=sy::inspect(p);CHECK(d.hash.size()==64);CHECK(d.format=="PNG");CHECK(d.pages.size()==1);CHECK(d.pages[0].regions.empty());
 auto hash=d.hash;auto report=sy::report(d);CHECK(report.find(hash)!=std::string::npos);
 auto output=base/"report.html";fs::remove(output);sy::saveReport(output,report);CHECK(fs::file_size(output)==report.size());
 bool refused=false;try{sy::saveReport(p,report);}catch(...){refused=true;}CHECK(refused);CHECK(sy::inspect(p).hash==hash);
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
 auto narrowDoc=sy::inspect(narrowPath);CHECK(narrowDoc.previews[0].w==1&&narrowDoc.previews[0].h==1200);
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
 CHECK(jd.engine_results.size()==1);const auto& quant=jd.engine_results[0];
 CHECK(quant.id=="jpeg-quantization-tables"&&quant.version=="1.0");CHECK(quant.status==sy::EngineStatus::analyzed);
 CHECK(!quant.evidence.empty()&&std::any_of(quant.evidence.begin(),quant.evidence.end(),[](const auto& item){return item.rfind("DQT id=",0)==0;}));
 CHECK(!quant.limitations.empty()&&quant.settings.size()==3);CHECK(sy::report(jd).find("zigzag-values=")!=std::string::npos);
#ifdef _WIN32
 auto isolatedJpeg=sy::inspectIsolated(j);CHECK(isolatedJpeg.engine_results.size()==1);
 CHECK(isolatedJpeg.engine_results[0].evidence==quant.evidence&&isolatedJpeg.engine_results[0].settings==quant.settings);
#endif
 std::vector<unsigned char> jpegBytes;{std::ifstream f(j,std::ios::binary);jpegBytes.assign(std::istreambuf_iterator<char>(f),{});}
 CHECK(jd.hash==sy::sha256(jpegBytes));
 const std::array<unsigned char,2> dqtMarker{0xff,0xdb};auto dqt=std::search(jpegBytes.begin(),jpegBytes.end(),dqtMarker.begin(),dqtMarker.end());CHECK(dqt!=jpegBytes.end());
 const auto firstTableInfo=jpegBytes[static_cast<size_t>(dqt-jpegBytes.begin())+4];const unsigned firstPrecision=firstTableInfo>>4,firstTableId=firstTableInfo&15;CHECK(firstPrecision<=1&&firstTableId<=3);
 std::string expectedValues;size_t quantOffset=static_cast<size_t>(dqt-jpegBytes.begin())+5;
 for(size_t k=0;k<64;++k){if(k)expectedValues+=",";unsigned value=firstPrecision?((unsigned(jpegBytes[quantOffset])<<8)|jpegBytes[quantOffset+1]):jpegBytes[quantOffset];quantOffset+=firstPrecision?2:1;expectedValues+=std::to_string(value);}
 const std::string expectedValuesField="zigzag-values="+expectedValues;
 CHECK(std::any_of(quant.evidence.begin(),quant.evidence.end(),[&](const auto& item){return item.find("DQT id="+std::to_string(firstTableId)+" precision="+(firstPrecision?"16":"8")+"-bit ") == 0&&item.find(expectedValuesField)!=std::string::npos;}));
 auto invalidJpeg=jpegBytes;const auto markerOffset=static_cast<size_t>(dqt-jpegBytes.begin());CHECK(markerOffset+6<invalidJpeg.size());
 invalidJpeg[markerOffset+5]=0;auto badJpeg=base/"zero-quantization.jpg";
 {std::ofstream f(badJpeg,std::ios::binary);CHECK(bool(f.write(reinterpret_cast<const char*>(invalidJpeg.data()),static_cast<std::streamsize>(invalidJpeg.size()))));}
 refused=false;try{(void)sy::inspect(badJpeg);}catch(const std::runtime_error& e){refused=std::string(e.what()).find("Zero JPEG quantization value")!=std::string::npos;}CHECK(refused);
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
 winrt::uninit_apartment();
#endif
 fs::remove_all(base);std::cout<<"document integration checks passed\n";
}

#include "document.hpp"
#include <opencv2/imgcodecs.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#include <winrt/base.h>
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
 auto j=base/"sample.jpg";CHECK(cv::imwrite(j.string(),im));CHECK(sy::inspect(j).format=="JPEG");
 auto bad=base/"bad.pdf";{std::ofstream f(bad);f<<"%PDF-invalid";}refused=false;try{sy::inspect(bad);}catch(...){refused=true;}CHECK(refused);
#ifdef _WIN32
 // Build a valid single-page PDF fixture with calculated xref offsets.
 std::string pdf="%PDF-1.4\n";std::vector<size_t> offsets{0};
 std::vector<std::string> obj={"<< /Type /Catalog /Pages 2 0 R >>","<< /Type /Pages /Kids [3 0 R] /Count 1 >>","<< /Type /Page /Parent 2 0 R /MediaBox [0 0 300 400] /Resources << >> /Contents 4 0 R >>","<< /Length 0 >>\nstream\n\nendstream"};
 for(size_t k=0;k<obj.size();++k){offsets.push_back(pdf.size());pdf+=std::to_string(k+1)+" 0 obj\n"+obj[k]+"\nendobj\n";}
 auto xref=pdf.size();pdf+="xref\n0 5\n0000000000 65535 f \n";for(size_t k=1;k<offsets.size();++k){auto n=std::to_string(offsets[k]);pdf+=std::string(10-n.size(),'0')+n+" 00000 n \n";}
 pdf+="trailer\n<< /Size 5 /Root 1 0 R >>\nstartxref\n"+std::to_string(xref)+"\n%%EOF\n";
 auto valid=base/"valid.pdf";{std::ofstream f(valid,std::ios::binary);f<<pdf;}auto pd=sy::inspect(valid);CHECK(pd.pages.size()==1);CHECK(pd.format=="PDF");winrt::uninit_apartment();
#endif
 fs::remove_all(base);std::cout<<"document integration checks passed\n";
}

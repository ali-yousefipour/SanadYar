#include "document.hpp"
#include "group_analysis.hpp"
#include <iostream>
#ifdef _WIN32
#include <winrt/base.h>
#include <windows.h>
#include "worker_windows.hpp"
#endif
namespace fs=std::filesystem;
int run(const std::vector<fs::path>& args){
 if(args.size()>1&&(args[1]==fs::path("--help")||args[1]==fs::path("-h"))){
  std::cout<<"Usage: SanadYar-cli <document> <new-report.html> [tessdata-dir] [model.onnx] [--include-sensitive-barcode-data]\n"
             "       SanadYar-cli --compare <new-report.html> <image1> <image2> [image3 ...]\n";
  return 0;
 }
 if(args.size()>1&&args[1]==fs::path("--compare")){
  if(args.size()<5||args.size()>35){std::cerr<<"Usage: SanadYar-cli --compare <new-report.html> <image1> <image2> [up to 32 images]\n";return 2;}
  try{
   std::vector<fs::path> inputs(args.begin()+3,args.end());
   auto group=sy::compareGroup(inputs,fs::absolute(args[0]).parent_path()/"tessdata");
   sy::saveReport(args[2],sy::groupReport(group));
   std::cout<<"Compared "<<inputs.size()<<" files. Report written; indicators require expert review.\n";return 0;
  }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
#ifdef _WIN32
  catch(const winrt::hresult_error& e){std::cerr<<winrt::to_string(e.message())<<"\n";return 1;}
#endif
  catch(...){std::cerr<<"Group comparison failed\n";return 1;}
 }
 bool includeSensitiveBarcodePayload=false;std::vector<fs::path> positional;positional.reserve(args.size());
 for(const auto& arg:args){if(arg==fs::path("--include-sensitive-barcode-data"))includeSensitiveBarcodePayload=true;else positional.push_back(arg);}
 if(positional.size()<3||positional.size()>5){std::cerr<<"Usage: SanadYar-cli <document> <new-report.html> [tessdata-dir] [model.onnx] [--include-sensitive-barcode-data]\n";return 2;}
 try {
  auto tess=positional.size()>=4?positional[3]:fs::absolute(positional[0]).parent_path()/"tessdata";
  auto m=positional.size()==5?positional[4]:fs::path{};
  auto d=
#ifdef _WIN32
   sy::inspectIsolated(positional[1],tess,m);
#else
   sy::inspect(positional[1],tess,m);
#endif
  sy::saveReport(positional[2],sy::report(d,includeSensitiveBarcodePayload));
  std::cout<<"SHA-256: "<<d.hash<<"\nPages: "<<d.pages.size()<<"\nReport written; inspect indicators, not a forgery verdict.\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
#ifdef _WIN32
 catch(const winrt::hresult_error& e){std::cerr<<winrt::to_string(e.message())<<"\n";return 1;}
#endif
 catch(...){std::cerr<<"Analysis failed\n";return 1;}
}
#ifdef _WIN32
int wmain(int argc,wchar_t**argv){winrt::init_apartment();std::vector<fs::path> args;for(int i=0;i<argc;++i)args.emplace_back(argv[i]);int r=run(args);winrt::uninit_apartment();return r;}
#else
int main(int argc,char**argv){std::vector<fs::path> args;for(int i=0;i<argc;++i)args.emplace_back(argv[i]);return run(args);}
#endif

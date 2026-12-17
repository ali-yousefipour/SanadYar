#include "document.hpp"
#include <iostream>
#ifdef _WIN32
#include <winrt/base.h>
#include <windows.h>
#include "worker_windows.hpp"
#endif
namespace fs=std::filesystem;
int run(const std::vector<fs::path>& args){
 if(args.size()<3||args.size()>5){std::cerr<<"Usage: SanadYar-cli <document> <new-report.html> [tessdata-dir] [model.onnx]\n";return 2;}
 try {
  auto tess=args.size()>=4?args[3]:fs::absolute(args[0]).parent_path()/"tessdata";
  auto m=args.size()==5?args[4]:fs::path{};
  auto d=
#ifdef _WIN32
   sy::inspectIsolated(args[1],tess,m);
#else
   sy::inspect(args[1],tess,m);
#endif
  sy::saveReport(args[2],sy::report(d));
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

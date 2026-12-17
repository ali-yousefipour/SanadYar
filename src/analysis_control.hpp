#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <stop_token>
namespace sy {
class AnalysisCancelled : public std::runtime_error {
public:
 AnalysisCancelled():std::runtime_error("Analysis cancelled"){}
};
struct AnalysisControl {
 std::stop_token stop;
 std::function<void(unsigned completed,unsigned total)> progress;
 void checkpoint() const {if(stop.stop_requested())throw AnalysisCancelled();}
 void notify(unsigned completed,unsigned total) const {
  checkpoint();
  if(progress)progress(completed,total);
  checkpoint();
 }
};
class AnalysisBudget {
 std::uint64_t used_{};
public:
 static constexpr std::uint64_t maxPagePixels=24000000;
 static constexpr std::uint64_t maxTotalPixels=200000000;
 static constexpr unsigned maxDimension=12000;
 static constexpr unsigned maxPages=50;
 static constexpr std::uint64_t maxPreviewBytes=64ull*1024*1024;
 static constexpr unsigned maxPreviewEdge=1200;
 void ensure(std::uint64_t w,std::uint64_t h) const {
  if(!w||!h||w>maxDimension||h>maxDimension||w*h>maxPagePixels)
   throw std::runtime_error("Raster dimensions exceed safety limit");
  if(w*h>maxTotalPixels-used_)throw std::runtime_error("Document cumulative pixel budget exceeded");
 }
 void consume(std::uint64_t w,std::uint64_t h){ensure(w,h);used_+=w*h;}
 std::uint64_t used() const noexcept{return used_;}
 static unsigned previewEdge(unsigned pages){
  if(!pages||pages>maxPages)throw std::runtime_error("PDF page limit: 1 to 50");
  return std::min(maxPreviewEdge,static_cast<unsigned>(std::sqrt(double(maxPreviewBytes/(3ull*pages)))));
 }
};
}

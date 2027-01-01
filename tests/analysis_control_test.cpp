#include "analysis_control.hpp"
#include <iostream>
#include <limits>
#include <vector>
#include <utility>
#define CHECK(x) do {if(!(x))throw std::runtime_error(#x);}while(false)
int main(){
 using namespace sy;
 AnalysisBudget budget;
 for(int i=0;i<8;++i)budget.consume(6000,4000);
 CHECK(budget.used()==192000000);
 budget.ensure(4000,2000);CHECK(budget.used()==192000000);
 budget.consume(4000,2000);CHECK(budget.used()==AnalysisBudget::maxTotalPixels);
 auto rejected=[](auto fn){try{fn();}catch(const std::runtime_error&){return true;}return false;};
 CHECK(rejected([&]{budget.consume(1,1);}));
 CHECK(budget.used()==AnalysisBudget::maxTotalPixels);
 AnalysisBudget empty;
 CHECK(rejected([&]{empty.consume(0,1);}));
 CHECK(rejected([&]{empty.consume(12001,1);}));
 CHECK(rejected([&]{empty.consume(std::numeric_limits<std::uint64_t>::max(),2);}));
 CHECK(rejected([&]{empty.consume(6000,4001);}));
 CHECK(empty.used()==0);
 for(unsigned n=1;n<=AnalysisBudget::maxPages;++n){
  auto edge=AnalysisBudget::previewEdge(n);
  CHECK(edge>0&&edge<=AnalysisBudget::maxPreviewEdge);
  CHECK(3ull*n*edge*edge<=AnalysisBudget::maxPreviewBytes);
 }
 CHECK(rejected([]{AnalysisBudget::previewEdge(0);}));
 CHECK(rejected([]{AnalysisBudget::previewEdge(51);}));
 std::stop_source stop;
 std::vector<std::pair<unsigned,unsigned>> progress;
 AnalysisControl control{stop.get_token(),[&](unsigned completed,unsigned total){progress.emplace_back(completed,total);if(completed==1)stop.request_stop();}};
 control.notify(0,2);CHECK(progress.size()==1);
 bool cancelled=false;try{control.notify(1,2);}catch(const AnalysisCancelled&){cancelled=true;}
 CHECK(cancelled&&progress.size()==2);
 cancelled=false;try{control.notify(2,2);}catch(const AnalysisCancelled&){cancelled=true;}
 CHECK(cancelled&&progress.size()==2);
 std::cout<<"Analysis budgets, preview cap and cancellation checks passed\n";
}

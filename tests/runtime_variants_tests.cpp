#include "core/pipeline.hpp"
#include "runtime/vm.hpp"
#include <sstream>
using namespace cvm;
int main() {
    for(auto text:{"let n=4;while(n>0){n=n-1;}print n;n","let n=9223372036854775807; n=n+1;"}) {
        auto c=compile(Source(text),{},OptimizationOptions{2});
        if(c.error) return 1;
        Globals expected;
        std::istringstream input; std::ostringstream output;
        auto ref=execute(c.chunk,expected,input,output);
        for(bool threaded:{false,true}) for(bool indexed:{false,true}) {
            Globals g; std::ostringstream actual;
            auto r=execute(c.chunk,g,input,actual,nullptr,{threaded,indexed});
            if(r.value!=ref.value || g!=expected || output.str()!=actual.str() ||
               bool(r.error)!=bool(ref.error) || (r.error && (r.error->message!=ref.error->message ||
               r.error->span.begin!=ref.error->span.begin))) return 1;
        }
    }
}

#include "core/pipeline.hpp"
#include "core/interner.hpp"
#include "cli/debug_output.hpp"
#include "runtime/vm.hpp"
#include <sstream>
using namespace cvm;
int main() {
    Interner names; auto id=names.intern(std::string("count"));
    if(id==names.intern("other") || id!=names.intern("count")) return 1;
    std::ostringstream debug; OptimizationOptions optimized{2}; optimized.dump=&debug;
    auto sample=compile(Source("2+3"),{},optimized);
    if(sample.error || debug.str().find("after peephole")==std::string::npos) return 1;
    DispatchConfig traced; traced.trace=&debug; Globals state;std::istringstream input;
    if(execute(sample.chunk,state,input,debug,nullptr,traced).error ||
       debug.str().find("Return [5]")==std::string::npos) return 1;
    std::string many="{";
    for(int i=0;i<320;++i) many+="let v"+std::to_string(i)+"="+std::to_string(i)+";";
    many+="print v319;}";
    for(int level:{0,1,2}) {
        OptimizationOptions opt{level}; opt.wide=true;opt.arena=true;
        for(auto text:{many,std::string("print false and (input==1); true or (1/0==1)")}) {
            auto c=compile(Source(text),{},opt);
            if(c.error || compile_stats(c.chunk).empty()) return 1;
            for(bool fast:{false,true}) {
                std::istringstream in("1"); std::ostringstream out; Globals g;
                DispatchConfig d; d.fast=fast;
                auto r=execute(c.chunk,g,in,out,nullptr,d);
                if(r.error || in.peek()!='1') return 1;
                if(text==many ? out.str()!="319\n" : (out.str()!="false\n" || r.value!=Value{true})) return 1;
            }
        }
    }
    auto countdown=compile(Source("let n=3;while(n>0){n=n-1;}n"),{},OptimizationOptions{2});
    Globals countdown_globals;std::istringstream no_input;std::ostringstream no_output;
    if(execute(countdown.chunk,countdown_globals,no_input,no_output,nullptr,{false,false,true}).value
       !=Value{std::int64_t{0}}) return 1;
    Chunk invalid; invalid.code={2,19};invalid.spans={{0,{}},{1,{}}};
    Globals g; std::istringstream in;std::ostringstream out;
    return !execute(invalid,g,in,out,nullptr,{false,false,true}).error;
}

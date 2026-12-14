#include "runtime/profiler.hpp"
#include <sstream>
namespace cvm {
void Profile::record(Op op) {
    ++instructions; ++counts[op];
    if(previous) ++pairs[{*previous,op}];
    previous=op;
}
std::string Profile::report() const {
    std::ostringstream out; out<<"instructions "<<instructions<<'\n';
    for(auto [op,count]:counts) out<<mnemonic(op)<<' '<<count<<'\n';
    for(auto [pair,count]:pairs) out<<mnemonic(pair.first)<<' '<<mnemonic(pair.second)<<' '<<count<<'\n';
    return out.str();
}
}

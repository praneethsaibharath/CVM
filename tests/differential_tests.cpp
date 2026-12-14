#include "runtime/session.hpp"
#include <sstream>
#include <tuple>
std::string generated_program(unsigned);
using namespace cvm;
auto observe(const Source& src,int level=0) {
    std::istringstream in("17\n"); std::ostringstream out,err;
    auto status=Session{}.submit(src,in,out,err,{false,false,OptimizationOptions{level}});
    return std::tuple(status,out.str(),err.str());
}
int main() {
    for(unsigned seed=0;seed<200;++seed) {
        Source s(generated_program(seed));
        auto reference=observe(s);
        if(reference!=observe(s,1) || reference!=observe(s,2)) return 1;
    }
    Source s("print 2;\n1 / 0");
    auto [status,out,err]=observe(s);
    return status!=Status::RuntimeError || out!="2\n" || err!="2:3: division by zero\n1 / 0\n  ^\n";
}

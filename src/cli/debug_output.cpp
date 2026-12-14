#include "cli/debug_output.hpp"
#include "bytecode/verifier.hpp"
#include <sstream>
namespace cvm {
std::string compile_stats(const Chunk& c) {
    auto verified=verify(c);
    std::ostringstream out;
    out<<"bytes "<<c.code.size()<<" instructions "<<c.spans.size()<<" constants "<<c.constants.size()
       <<" locals "<<c.locals<<" max_stack "<<verified.max_depth<<'\n';
    return out.str();
}
}

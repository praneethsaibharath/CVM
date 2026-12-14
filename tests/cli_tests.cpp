#include "cli/repl.hpp"
#include <sstream>
using namespace cvm;
int main() {
    std::istringstream in("let x=1;\nwhile(x<3){\nx=x+1;\n}\n1/0\nx\n");
    std::ostringstream out,err;
    if(repl(in,out,err,{}) || out.str()!="3\n" || err.str().find("division by zero")==std::string::npos) return 1;
    std::istringstream unfinished("{\n");
    return repl(unfinished,out,err,{})!=65;
}

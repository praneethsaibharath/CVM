#include "frontend/resolver.hpp"
#include "frontend/lexer.hpp"
using namespace cvm;
Resolution check(std::string text,const Symbols& initial={}) {
    Source source(std::move(text));
    auto p=parse(source,lex(source).tokens);
    if(p.error) throw *p.error;
    return resolve(p.program,initial);
}
int main() {
    auto a=check("let x=1; {let x=x+1; x=x+1;} x");
    if(a.error || a.local_count!=1 || a.bindings.at(16).local || !a.bindings.at(14).local) return 1;
    for(auto text:{"let n=n;", "let a=1;let a=2;", "{let a=1;} a", "true+1",
                   "if(false){print z;}", "while(1){}", "x=false;"}) {
        auto failure=check(text,a.globals);
        if(!failure.error || failure.globals!=a.globals) return 1;
    }
    return check("x=3; x",a.globals).error.has_value();
}

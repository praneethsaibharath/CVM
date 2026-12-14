#include "frontend/parser.hpp"
#include "frontend/ast_printer.hpp"
#include "frontend/lexer.hpp"
#include <stdexcept>
using namespace cvm;
ParseResult read(std::string text) {
    Source s(std::move(text)); return parse(s,lex(s).tokens);
}
int main() {
    auto p = read("8-3-2*4");
    if (p.error || print_ast(p.program)!="(program (result (- (- 8 3) (* 2 4))))" ||
        p.program[0].expression->token.span.begin != 3) return 1;
    if (print_ast(read("(1+2)*3").program)!="(program (result (* (+ 1 2) 3)))") return 1;
    auto nested = read("let n=input; while(n<2){if(true){n=n+1;}else{{print n;}}} n");
    if (nested.error || nested.program.size()!=3) return 1;
    if (!read("{ print 1;").incomplete || read("{ print ;").incomplete || !read("{1}").error) return 1;
    if (read("-9223372036854775808").error || !read("9223372036854775808").error) return 1;
}

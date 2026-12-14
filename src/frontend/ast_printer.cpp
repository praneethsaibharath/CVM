#include "frontend/ast_printer.hpp"
#include <sstream>
namespace cvm {
namespace {
void expr(std::ostream& out,const Expr& e) {
    if(e.call) {
        out<<"(call "<<e.spelling;
        for(auto& arg:e.arguments) {out<<' ';expr(out,*arg);}
        out<<')';return;
    }
    if (!e.right) { out << e.spelling; return; }
    out << '(' << e.spelling << ' ';
    if (e.left) { expr(out,*e.left); out << ' '; }
    expr(out,*e.right);
    out << ')';
}
void body(std::ostream& out,const Program& program) {
    for (const auto& s : program) {
        static constexpr const char* names[] = {"let","assign","print","discard","result","block","if","while","fn","return"};
        out << " (" << names[static_cast<unsigned>(s.kind)];
        if (s.kind == StatementKind::Declare || s.kind == StatementKind::Assign) out << ' ' << s.name;
        if(s.kind==StatementKind::Function) {out<<' '<<s.name;for(auto& param:s.parameters) out<<' '<<param.first;}
        if (s.expression) { out << ' '; expr(out,*s.expression); }
        body(out,s.body);
        if (s.kind == StatementKind::If && !s.name.empty()) {
            out << " (else"; body(out,s.alternative); out << ')';
        }
        out << ')';
    }
}
}
std::string print_ast(const Program& p) {
    std::ostringstream out;
    out << "(program"; body(out,p); out << ')';
    return out.str();
}
}

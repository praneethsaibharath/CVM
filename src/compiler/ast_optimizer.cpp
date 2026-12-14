#include "compiler/ast_optimizer.hpp"
#include "runtime/arithmetic.hpp"
#include <stdexcept>
namespace cvm {
namespace {
using K=TokenKind;
using S=StatementKind;
std::optional<Value> literal(const Expr& e) {
    if(e.token.kind==K::Integer) return Value{e.integer};
    if(e.token.kind==K::True || e.token.kind==K::False) return Value{e.token.kind==K::True};
    return {};
}
void replace(Expr& e,Value value) {
    e.left.reset(); e.right.reset(); e.spelling=format_value(value);
    if(auto n=std::get_if<std::int64_t>(&value)) { e.token.kind=K::Integer; e.integer=*n; }
    else e.token.kind=std::get<bool>(value)?K::True:K::False;
}
struct Pass {
    OptimizationOptions options;
    const Resolution& resolution;
    std::unordered_map<std::string,Value> known;
    std::string key(SourceSpan span) const {
        auto& b=resolution.bindings.at(span.begin);
        return b.local ? "#"+std::to_string(b.slot) : b.name;
    }
    void expr(AstPtr<Expr>& p) {
        if(p->call) {
            for(auto& arg:p->arguments) expr(arg);
            known.clear();return;
        }
        if(p->token.kind==K::Identifier && options.level>=2 && options.propagate) {
            auto it=known.find(key(p->token.span));
            if(it!=known.end()) replace(*p,it->second);
        }
        if(!p->right) return;
        if(p->left) expr(p->left);
        expr(p->right);
        if(p->token.kind==K::And || p->token.kind==K::Or) {
            auto left=literal(*p->left);
            if(options.fold && left) {
                if(std::get<bool>(*left)==(p->token.kind==K::Or)) replace(*p,*left);
                else {auto rhs=std::move(p->right);p=std::move(rhs);}
            }
            return;
        }
        auto right=literal(*p->right);
        auto left=p->left?literal(*p->left):std::optional<Value>{};
        if(options.fold && right && (left || !p->left)) {
            auto op=expression_op(p->token.kind,!p->left);
            try { replace(*p,left?binary(op,*left,*right):unary(op,*right)); }
            catch(const std::runtime_error&) { /* Preserve a runtime trap and its original location. */ }
        } else if(options.identities && p->left && right) {
            auto kind=p->token.kind;
            if(((kind==K::Plus || kind==K::Minus) && right==Value{std::int64_t{0}}) ||
               (kind==K::Star && right==Value{std::int64_t{1}})) {
                auto keep=std::move(p->left); p=std::move(keep);
            }
        }
    }
    void body(Program& program) {
        for(auto& s:program) {
            if(s.kind==S::Function) {known.clear();body(s.body);known.clear();continue;}
            if(s.kind==S::While) known.clear();
            if(s.expression) expr(s.expression);
            if(s.kind==S::Assign || s.kind==S::Declare) {
                auto k=key(s.token.span); auto v=literal(*s.expression);
                if(v) known[k]=*v; else known.erase(k);
            }
            if(s.kind==S::If || s.kind==S::While) {
                auto condition=literal(*s.expression);
                if(options.dead && condition && (s.kind==S::If || !std::get<bool>(*condition))) {
                    if(!std::get<bool>(*condition)) s.body=std::move(s.alternative);
                    s.kind=S::Block; s.expression.reset(); s.alternative.clear();
                }
            }
            if(s.kind==S::If || s.kind==S::While || s.kind==S::Block) {
                known.clear(); body(s.body); known.clear(); body(s.alternative); known.clear();
            }
        }
    }
};
}
void optimize_ast(Program& p,const Resolution& r,OptimizationOptions options) {
    if(options.level) Pass{options,r,{}}.body(p);
}
}

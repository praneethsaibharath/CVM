#include "frontend/resolver.hpp"
#include "core/interner.hpp"
namespace cvm {
namespace {
using K = TokenKind;
using S = StatementKind;
struct Resolver {
    Resolution result;
    Interner names;
    std::unordered_map<std::string,std::size_t> functions;
    bool in_function{};
    std::vector<std::unordered_map<std::size_t,Binding>> scopes;
    Binding lookup(const std::string& name,SourceSpan span) {
        auto id=names.intern(name);
        for (auto it=scopes.rbegin();it!=scopes.rend();++it) {
            auto found=it->find(id);
            if(found!=it->end()) return found->second;
        }
        if(auto type=find_global(result.globals,name)) return {*type,name,false,0};
        throw Diagnostic{span,"undefined variable"};
    }
    Type expr(const Expr& e) {
        if(e.call) {
            if(!functions.contains(e.spelling)) throw Diagnostic{e.token.span,"undefined function"};
            if(functions.at(e.spelling)!=e.arguments.size()) throw Diagnostic{e.token.span,"argument count mismatch"};
            for(auto& arg:e.arguments) if(expr(*arg)!=Type::Integer) throw Diagnostic{arg->span,"type mismatch"};
            return Type::Integer;
        }
        if (!e.right) {
            if(e.token.kind==K::Identifier) {
                auto binding=lookup(e.spelling,e.token.span);
                result.bindings.emplace(e.token.span.begin,binding);
                return binding.type;
            }
            return e.token.kind==K::True || e.token.kind==K::False ? Type::Boolean : Type::Integer;
        }
        auto left=e.left ? expr(*e.left) : Type::Integer;
        auto right=expr(*e.right);
        auto kind=e.token.kind;
        if(kind==K::EqualEqual || kind==K::BangEqual) {
            if(left!=right) throw Diagnostic{e.token.span,"type mismatch"};
            return Type::Boolean;
        }
        if(kind==K::And || kind==K::Or) {
            if(left!=Type::Boolean || right!=Type::Boolean) throw Diagnostic{e.token.span,"type mismatch"};
            return Type::Boolean;
        }
        if(kind==K::Bang) {
            if(right!=Type::Boolean) throw Diagnostic{e.token.span,"type mismatch"};
            return Type::Boolean;
        }
        if(left!=Type::Integer || right!=Type::Integer) throw Diagnostic{e.token.span,"type mismatch"};
        if(kind==K::Less || kind==K::Greater || kind==K::LessEqual || kind==K::GreaterEqual)
            return Type::Boolean;
        return Type::Integer;
    }
    void block(const Program& p) {
        scopes.emplace_back(); visit(p); scopes.pop_back();
    }
    void visit(const Program& p) {
        for(const auto& s:p) {
            if(s.kind==S::Function) {
                if(!scopes.empty()) throw Diagnostic{s.token.span,"function must be top level"};
                scopes.emplace_back();
                for(auto& [name,span]:s.parameters) {
                    Binding param{Type::Integer,name,true,result.local_count++};
                    if(!scopes.back().emplace(names.intern(name),param).second) throw Diagnostic{span,"duplicate declaration"};
                    result.bindings.emplace(span.begin,param);
                }
                in_function=true;visit(s.body);in_function=false;scopes.pop_back();continue;
            }
            if(s.kind==S::Return && !in_function) throw Diagnostic{s.token.span,"return outside function"};
            if(s.kind==S::Block) { block(s.body); continue; }
            auto type=expr(*s.expression);
            if(s.kind==S::Return && type!=Type::Integer) throw Diagnostic{s.expression->span,"type mismatch"};
            if(s.kind==S::If || s.kind==S::While) {
                if(type!=Type::Boolean) throw Diagnostic{s.expression->span,"type mismatch"};
                block(s.body); block(s.alternative);
            } else if(s.kind==S::Declare) {
                Binding b{type,s.name,!scopes.empty(),result.local_count};
                bool inserted=b.local ? scopes.back().emplace(names.intern(s.name),b).second :
                    result.globals.emplace(s.name,type).second;
                if(!inserted) throw Diagnostic{s.token.span,"duplicate declaration"};
                if(b.local) ++result.local_count;
                result.bindings.emplace(s.token.span.begin,b);
            } else if(s.kind==S::Assign) {
                auto b=lookup(s.name,s.token.span);
                if(b.type!=type) throw Diagnostic{s.token.span,"type mismatch"};
                result.bindings.emplace(s.token.span.begin,b);
            }
        }
    }
};
}
Resolution resolve(const Program& program,const Symbols& initial) {
    Resolver r;
    r.result.globals=initial;
    try {
        for(auto& s:program) if(s.kind==S::Function && !r.functions.emplace(s.name,s.parameters.size()).second)
            throw Diagnostic{s.token.span,"duplicate function"};
        r.visit(program);
    }
    catch(const Diagnostic& error) { return {initial,{},0,error}; }
    return r.result;
}
}

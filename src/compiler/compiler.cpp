#include "compiler/compiler.hpp"
#include <algorithm>
#include <stdexcept>
namespace cvm {
Op expression_op(TokenKind k,bool prefix) {
    using K=TokenKind;
    switch(k) {
        case K::Plus:return Op::Add;
        case K::Minus:return prefix?Op::Neg:Op::Sub;
        case K::Star:return Op::Mul;
        case K::Slash:return Op::Div;
        case K::Percent:return Op::Mod;
        case K::Less:return Op::Less;
        case K::LessEqual:return Op::LessEqual;
        case K::Greater:return Op::Greater;
        case K::GreaterEqual:return Op::GreaterEqual;
        case K::Bang:return Op::Not;
        case K::BangEqual:return Op::NotEqual;
        case K::EqualEqual:return Op::Equal;
        default:throw std::logic_error("invalid expression operator");
    }
}
namespace {
struct Compiler {
    const Resolution& resolution;
    Assembly a;
    std::unordered_map<std::string,std::size_t> functions;
    void emit(Op op,SourceSpan span,std::size_t operand=0) { a.instructions.push_back({op,operand,span}); }
    std::size_t label() { a.labels.push_back(0); return a.labels.size()-1; }
    void mark(std::size_t id) { a.labels.at(id)=a.instructions.size(); }
    void variable(SourceSpan span,Op local,Op global) {
        auto& b=resolution.bindings.at(span.begin);
        if(b.local) { emit(local,span,b.slot); return; }
        auto& names=a.chunk.names;
        auto it=std::find(names.begin(),names.end(),b.name);
        auto index=static_cast<std::size_t>(it-names.begin());
        if(it==names.end()) names.push_back(b.name);
        emit(global,span,index);
    }
    void expr(const Expr& e) {
        using K=TokenKind;
        if(e.call) {
            for(auto& arg:e.arguments) expr(*arg);
            emit(Op::Call,e.token.span,functions.at(e.spelling));return;
        }
        if(e.token.kind==K::And || e.token.kind==K::Or) {
            auto alternate=label(),end=label();
            expr(*e.left);
            emit(Op::JumpIfFalse,e.token.span,alternate);
            auto constant=[&](bool v) {
                emit(Op::Const,e.token.span,a.chunk.constants.size()); a.chunk.constants.emplace_back(v);
            };
            if(e.token.kind==K::And) expr(*e.right); else constant(true);
            emit(Op::Jump,e.token.span,end); mark(alternate);
            if(e.token.kind==K::And) constant(false); else expr(*e.right);
            mark(end); return;
        }
        if(e.right) {
            if(e.left) expr(*e.left);
            expr(*e.right);
            emit(expression_op(e.token.kind,!e.left),e.token.span);
        } else if(e.token.kind==K::Identifier) variable(e.token.span,Op::LoadLocal,Op::LoadGlobal);
        else if(e.token.kind==K::Input) emit(Op::Input,e.token.span);
        else {
            emit(Op::Const,e.token.span,a.chunk.constants.size());
            a.chunk.constants.push_back(e.token.kind==K::Integer ? Value{e.integer} : Value{e.token.kind==K::True});
        }
    }
    void body(const Program& p) {
        using S=StatementKind;
        for(const auto& s:p) {
            if(s.kind==S::Function) continue;
            if(s.kind==S::Block) { body(s.body); continue; }
            auto span=s.token.span;
            if(s.kind==S::While || s.kind==S::If) {
                auto start=label(),other=label();
                mark(start); expr(*s.expression); emit(Op::JumpIfFalse,span,other);
                body(s.body);
                if(s.kind==S::While) emit(Op::Jump,span,start);
                if(s.alternative.empty()) mark(other);
                else {
                    auto end=label(); emit(Op::Jump,span,end); mark(other);
                    body(s.alternative); mark(end);
                }
                continue;
            }
            expr(*s.expression);
            switch(s.kind) {
                case S::Declare: variable(span,Op::StoreLocal,Op::DefineGlobal); break;
                case S::Assign: variable(span,Op::StoreLocal,Op::StoreGlobal); break;
                case S::Print: emit(Op::Print,span); break;
                case S::Discard: emit(Op::Pop,s.expression->span); break;
                case S::Return: emit(Op::Leave,span);break;
                case S::Result: emit(Op::Return,s.expression->span); break;
                default: throw std::logic_error("invalid statement");
            }
        }
    }
};
}
Assembly lower(const Program& p,const Resolution& r,SourceSpan eof) {
    Compiler c{r,{},{}};
    for(auto& s:p) if(s.kind==StatementKind::Function) c.functions.emplace(s.name,c.label());
    c.a.chunk.locals=r.local_count; c.body(p);
    if(p.empty() || p.back().kind!=StatementKind::Result) c.emit(Op::Halt,eof);
    for(auto& s:p) if(s.kind==StatementKind::Function) {
        c.mark(c.functions.at(s.name));c.emit(Op::Enter,s.token.span,s.parameters.size());
        for(auto it=s.parameters.rbegin();it!=s.parameters.rend();++it)
            c.variable(it->second,Op::StoreLocal,Op::StoreGlobal);
        c.body(s.body);
        c.emit(Op::Const,s.token.span,c.a.chunk.constants.size());c.a.chunk.constants.emplace_back(std::int64_t{0});
        c.emit(Op::Leave,s.token.span);
    }
    return std::move(c.a);
}
}

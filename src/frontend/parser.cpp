#include "frontend/parser.hpp"
#include <charconv>
#include <limits>
#include <utility>

namespace cvm {
namespace {
using K = TokenKind;
using S = StatementKind;
int precedence(K kind) {
    switch (kind) {
        case K::EqualEqual: case K::BangEqual: return 3;
        case K::Less: case K::LessEqual: case K::Greater: case K::GreaterEqual: return 4;
        case K::Plus: case K::Minus: return 5;
        case K::Star: case K::Slash: case K::Percent: return 6;
        case K::Or: return 1;
        case K::And: return 2;
        default: return 0;
    }
}
struct Failure { Diagnostic diagnostic; bool incomplete; };
class Parser {
    std::shared_ptr<AstArena> arena;
    AstAllocationStats* stats;
    const Source& source;
    std::span<const Token> tokens;
    std::size_t pos{}, blocks{};
    Token peek() const { return tokens[pos]; }
    bool at(K kind) const { return peek().kind == kind; }
    Token take() { return tokens[pos++]; }
    Token require(K kind, const char* message) {
        if (!at(kind)) throw Failure{{peek().span,message}, blocks != 0 && at(K::EndOfFile)};
        return take();
    }
    AstPtr<Expr> node(Token token) {
        if(stats) {
            ++stats->nodes;
            if(!arena) {++stats->upstream_allocations;stats->upstream_bytes+=sizeof(Expr);}
        }
        return make_node(arena,Expr{token,token.span,std::string(source.slice(token.span)),0,{},{}});
    }
    AstPtr<Expr> prefix() {
        auto token = peek();
        if (at(K::LeftParen)) {
            take();
            auto value = expression();
            value->span = {token.span.begin,require(K::RightParen,"Expected ')'.").span.end};
            return value;
        }
        if (at(K::Minus) || at(K::Bang)) {
            take();
            if (token.kind == K::Minus && at(K::Integer)) {
                auto digits = source.slice(peek().span);
                digits.remove_prefix(std::min(digits.find_first_not_of('0'),digits.size()));
                if (digits == "9223372036854775808") {
                    auto value = node(take());
                    value->integer = std::numeric_limits<std::int64_t>::min();
                    value->span.begin = token.span.begin;
                    value->spelling = std::to_string(value->integer);
                    return value;
                }
            }
            auto value = node(token);
            value->right = prefix();
            value->span.end = value->right->span.end;
            return value;
        }
        if (!(at(K::Integer) || at(K::True) || at(K::False) || at(K::Input) || at(K::Identifier)))
            throw Failure{{token.span,"Expected an expression."},blocks != 0 && at(K::EndOfFile)};
        auto value = node(take());
        if(token.kind==K::Identifier && at(K::LeftParen)) {
            take(); value->call=true;
            while(!at(K::RightParen)) {
                value->arguments.push_back(expression());
                if(!at(K::Comma)) break;
                take();if(at(K::RightParen)) throw Failure{{peek().span,"Expected an argument."},false};
            }
            value->span.end=require(K::RightParen,"Expected ')'.").span.end;
            return value;
        }
        if (token.kind == K::Integer) {
            auto digits = source.slice(token.span);
            auto parsed = std::from_chars(digits.data(),digits.data()+digits.size(),value->integer);
            if (parsed.ec != std::errc{}) throw Failure{{token.span,"integer literal out of range"},false};
        }
        return value;
    }
    AstPtr<Expr> expression(int minimum = 1) {
        auto left = prefix();
        while (precedence(peek().kind) >= minimum) {
            auto op = take();
            auto result = node(op);
            result->left = std::move(left);
            result->right = expression(precedence(op.kind)+1);
            result->span = {result->left->span.begin,result->right->span.end};
            left = std::move(result);
        }
        return left;
    }
    Program block() {
        require(K::LeftBrace,"Expected '{'.");
        ++blocks;
        Program body;
        while (!at(K::RightBrace) && !at(K::EndOfFile)) body.push_back(statement());
        require(K::RightBrace,"Expected '}'.");
        --blocks;
        return body;
    }
    Statement statement() {
        Statement s{S::Discard,peek(),{},{},{},{}};
        if(at(K::Fn)) {
            s.definition_span.begin=take().span.begin; s.kind=S::Function;
            s.token=require(K::Identifier,"Expected function name.");s.name=source.slice(s.token.span);
            require(K::LeftParen,"Expected '('.");
            while(!at(K::RightParen)) {
                auto parameter=require(K::Identifier,"Expected parameter.");
                s.parameters.emplace_back(source.slice(parameter.span),parameter.span);
                if(!at(K::Comma)) break;
                take();if(at(K::RightParen)) throw Failure{{peek().span,"Expected parameter."},false};
            }
            require(K::RightParen,"Expected ')'.");s.body=block();s.definition_span.end=tokens[pos-1].span.end;return s;
        }
        if(at(K::Return)) {
            take();s.kind=S::Return;s.expression=expression();
            require(K::Semicolon,"Expected ';'.");return s;
        }
        if (at(K::LeftBrace)) {
            s.kind = S::Block;
            s.body = block();
            return s;
        }
        if (at(K::If) || at(K::While)) {
            s.kind = take().kind == K::If ? S::If : S::While;
            require(K::LeftParen,"Expected '('.");
            s.expression = expression();
            require(K::RightParen,"Expected ')'.");
            s.body = block();
            if (s.kind == S::If && at(K::Else)) {
                take();
                s.alternative = block();
                s.name = "else";
            }
            return s;
        }
        if (at(K::Let) || (at(K::Identifier) && tokens[pos+1].kind == K::Equal)) {
            s.kind = at(K::Let) ? S::Declare : S::Assign;
            if (at(K::Let)) take();
            s.token = require(K::Identifier,"Expected variable name.");
            s.name = source.slice(s.token.span);
            require(K::Equal,"Expected '='.");
        } else if (at(K::Print)) {
            take();
            s.kind = S::Print;
        }
        s.expression = expression();
        if (s.kind == S::Discard && blocks == 0 && at(K::EndOfFile)) s.kind = S::Result;
        else require(K::Semicolon,"Expected ';'.");
        return s;
    }
public:
    Parser(const Source& src,std::span<const Token> input,bool pooled,AstAllocationStats* counts): arena(pooled?std::make_shared<AstArena>(counts):nullptr),stats(counts),source(src),tokens(input) {}
    Program run() {
        Program result;
        while (!at(K::EndOfFile)) result.push_back(statement());
        return result;
    }
};
}
ParseResult parse(const Source& source,std::span<const Token> tokens,bool pooled,AstAllocationStats* stats) {
    if (tokens.empty() || tokens.back().kind != TokenKind::EndOfFile)
        return {{}, Diagnostic{{source.text().size(),source.text().size()},"Missing EOF token."},false};
    try { return {Parser(source,tokens,pooled,stats).run(),{},false}; }
    catch (const Failure& failure) { return {{},failure.diagnostic,failure.incomplete}; }
}
}

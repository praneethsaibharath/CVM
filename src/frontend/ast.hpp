#pragma once
#include "frontend/token.hpp"
#include "frontend/ast_arena.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace cvm {
struct Expr {
    Token token;
    SourceSpan span;
    std::string spelling;
    std::int64_t integer{};
    AstPtr<Expr> left, right;
    bool call{};
    std::vector<AstPtr<Expr>> arguments{};
};
enum class StatementKind { Declare, Assign, Print, Discard, Result, Block, If, While, Function, Return };
struct Statement {
    StatementKind kind;
    Token token;
    std::string name;
    AstPtr<Expr> expression;
    std::vector<Statement> body, alternative;
    std::vector<std::pair<std::string,SourceSpan>> parameters{};
    SourceSpan definition_span{};
};
using Program = std::vector<Statement>;
}

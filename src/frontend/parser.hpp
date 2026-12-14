#pragma once
#include "frontend/ast.hpp"
#include "core/diagnostic.hpp"
#include <optional>
#include <span>
namespace cvm {
struct ParseResult {
    Program program;
    std::optional<Diagnostic> error;
    bool incomplete{};
};
ParseResult parse(const Source&, std::span<const Token>,bool arena=false,AstAllocationStats* stats=nullptr);
}

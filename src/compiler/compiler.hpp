#pragma once
#include "frontend/resolver.hpp"
#include "bytecode/instruction.hpp"
namespace cvm {
Assembly lower(const Program&,const Resolution&,SourceSpan eof);
Op expression_op(TokenKind,bool unary);
}

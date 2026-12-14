#pragma once
#include "bytecode/chunk.hpp"
namespace cvm {
Value unary(Op,Value);
Value binary(Op,Value,Value);
}

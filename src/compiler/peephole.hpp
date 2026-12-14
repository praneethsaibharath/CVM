#pragma once
#include "bytecode/instruction.hpp"
#include "compiler/optimization_options.hpp"
namespace cvm { void optimize_instructions(Assembly&,OptimizationOptions); }

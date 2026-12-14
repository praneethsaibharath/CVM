#pragma once
#include "compiler/compiler.hpp"
#include "compiler/optimization_options.hpp"
namespace cvm { void optimize_ast(Program&,const Resolution&,OptimizationOptions); }

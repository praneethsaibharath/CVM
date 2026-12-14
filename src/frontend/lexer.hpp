#pragma once

#include "core/diagnostic.hpp"
#include "frontend/token.hpp"

#include <vector>

namespace cvm {

struct LexResult {
    std::vector<Token> tokens;
    std::vector<Diagnostic> diagnostics;
};

// Token spans refer to the supplied source. Invalid bytes are diagnosed and skipped.
[[nodiscard]] LexResult lex(const Source& source);

}

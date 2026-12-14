#pragma once

#include "core/source.hpp"

#include <string>

namespace cvm {

struct Diagnostic {
    SourceSpan span;
    std::string message;
};

[[nodiscard]] std::string render_diagnostic(const Source& source, const Diagnostic& diagnostic);

}

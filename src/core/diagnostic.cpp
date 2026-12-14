#include "core/diagnostic.hpp"

#include <sstream>

namespace cvm {

std::string render_diagnostic(const Source& source, const Diagnostic& diagnostic) {
    (void)source.slice(diagnostic.span);  // Validate both ends, including an empty EOF span.
    const auto offset = diagnostic.span.begin;
    const auto location = source.location(offset);
    const auto line_start = offset - (location.column - 1);
    const auto remaining = source.text().substr(line_start);
    const auto newline = remaining.find('\n');
    auto line = remaining.substr(0, newline);
    if (newline != std::string_view::npos && line.ends_with('\r')) {
        line.remove_suffix(1);
    }

    std::ostringstream out;
    out << location.line << ':' << location.column << ": " << diagnostic.message << '\n';
    out << line << '\n';
    for (char byte : line.substr(0, location.column - 1)) {
        out << (byte == '\t' ? '\t' : ' ');
    }
    out << "^\n";
    return out.str();
}

}

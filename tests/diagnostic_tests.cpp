#include "core/diagnostic.hpp"

#include <iostream>
#include <string>

int main() {
    const cvm::Source source("let x =");
    std::string message = "Expected an expression.";
    const auto eof = source.text().size();
    const cvm::Diagnostic diagnostic{{eof, eof}, message};
    message.clear();

    if (diagnostic.message != "Expected an expression.") {
        std::cerr << "Diagnostic lost its message.\n";
        return 1;
    }
    const auto location = source.location(diagnostic.span.begin);
    if (!source.slice(diagnostic.span).empty() || location.line != 1 || location.column != 8) {
        std::cerr << "Expected an empty diagnostic span at line 1, column 8.\n";
        return 1;
    }
    std::cout << "PASS: diagnostic owns its message and preserves its EOF span.\n";
    if (cvm::render_diagnostic(source, diagnostic) !=
        "1:8: Expected an expression.\nlet x =\n       ^\n") {
        std::cerr << "Incorrect EOF diagnostic.\n";
        return 1;
    }

    const cvm::Source lines("ok\r\n\tbad\r\n");
    if (cvm::render_diagnostic(lines, {{5, 10}, "Unexpected token."}) !=
            "2:2: Unexpected token.\n\tbad\n\t^\n" ||
        cvm::render_diagnostic(lines, {{9, 9}, "At newline."}) !=
            "2:6: At newline.\n\tbad\n\t   ^\n" ||
        cvm::render_diagnostic(lines, {{10, 10}, "Missing token."}) !=
            "3:1: Missing token.\n\n^\n") {
        std::cerr << "Incorrect multiline or CRLF diagnostic.\n";
        return 1;
    }
    std::cout << "PASS: diagnostic header, source line, and caret verified.\n";
}

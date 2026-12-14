#include "core/source.hpp"

#include <iostream>
#include <stdexcept>

int main() {
    std::string original = "let x = 7;";
    cvm::Source source(original);
    original.clear();

    const auto view = source.text();
    if (view != "let x = 7;" || view.substr(4, 1) != "x") {
        std::cerr << "Source ownership or byte offset check failed.\n";
        return 1;
    }

    const cvm::Source empty("");
    if (!empty.text().empty()) {
        std::cerr << "Expected an empty source.\n";
        return 1;
    }

    if (source.slice({0, 3}) != "let" || source.slice({4, 5}) != "x" ||
        !source.slice({10, 10}).empty() || !empty.slice({0, 0}).empty()) {
        std::cerr << "Valid source span check failed.\n";
        return 1;
    }

    const cvm::SourceSpan invalid[] = {{5, 4}, {0, 11}, {11, 11}};
    for (auto span : invalid) {
        try {
            (void)source.slice(span);
            std::cerr << "Invalid source span was accepted.\n";
            return 1;
        } catch (const std::out_of_range&) {
            // The source rejected this invalid span as expected.
        }
    }

    const cvm::Source mixed("a\r\nb\n\n");
    const cvm::SourceLocation expected[] = {
        {1, 1}, {1, 2}, {1, 3}, {2, 1}, {2, 2}, {3, 1}, {4, 1}
    };
    for (std::size_t offset = 0; offset <= mixed.text().size(); ++offset) {
        const auto actual = mixed.location(offset);
        if (actual.line != expected[offset].line || actual.column != expected[offset].column) {
            std::cerr << "Incorrect location at byte " << offset << '\n';
            return 1;
        }
    }
    const auto empty_eof = empty.location(0);
    const auto eof = source.location(source.text().size());
    if (empty_eof.line != 1 || empty_eof.column != 1 || eof.line != 1 || eof.column != 11) {
        std::cerr << "Incorrect EOF location.\n";
        return 1;
    }
    try {
        (void)mixed.location(mixed.text().size() + 1);
        std::cerr << "Offset past EOF was accepted.\n";
        return 1;
    } catch (const std::out_of_range&) {
        // Offsets may reach EOF but cannot exceed it.
    }
    std::cout << "PASS: source ownership, spans, and line/column lookup verified.\n";
}

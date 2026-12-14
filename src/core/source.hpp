#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace cvm {

struct SourceSpan {
    std::size_t begin{};
    std::size_t end{};  // Exclusive byte offset.
};

struct SourceLocation {
    std::size_t line;
    std::size_t column;  // One-based byte column.
};

class Source {
public:
    explicit Source(std::string text);

    [[nodiscard]] std::string_view text() const & noexcept;
    std::string_view text() const && = delete;

    [[nodiscard]] std::string_view slice(SourceSpan span) const &;
    std::string_view slice(SourceSpan span) const && = delete;

    [[nodiscard]] SourceLocation location(std::size_t offset) const;

private:
    std::string text_;
    std::vector<std::size_t> subsequent_line_starts_;  // Line 1 always starts at 0.
};

}

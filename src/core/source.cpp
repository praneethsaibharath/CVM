#include "core/source.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cvm {

Source::Source(std::string text) : text_(std::move(text)) {
    for (std::size_t i = 0; i < text_.size(); ++i) {
        if (text_[i] == '\n') {
            subsequent_line_starts_.push_back(i + 1);
        }
    }
}

std::string_view Source::text() const & noexcept {
    return text_;
}

std::string_view Source::slice(SourceSpan span) const & {
    if (span.begin > span.end || span.end > text_.size()) {
        throw std::out_of_range("Source span is outside the source text");
    }
    return text().substr(span.begin, span.end - span.begin);
}

SourceLocation Source::location(std::size_t offset) const {
    if (offset > text_.size()) {
        throw std::out_of_range("Source offset is past EOF");
    }
    const auto first = subsequent_line_starts_.begin();
    const auto next = std::upper_bound(first, subsequent_line_starts_.end(), offset);
    const auto line_start = next == first ? 0 : *(next - 1);
    return {static_cast<std::size_t>(next - first) + 1, offset - line_start + 1};
}

}

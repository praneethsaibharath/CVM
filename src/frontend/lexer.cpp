#include "frontend/lexer.hpp"

#include <optional>
#include <string_view>

namespace cvm {
namespace {

bool is_digit(char ch) {
    return ch >= '0' && ch <= '9';
}

bool is_name_start(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

TokenKind classify_name(std::string_view name) {
    static constexpr struct {
        std::string_view spelling;
        TokenKind kind;
    } keywords[] = {
        {"fn", TokenKind::Fn}, {"return",TokenKind::Return}, {"and", TokenKind::And}, {"or",TokenKind::Or}, {"let", TokenKind::Let}, {"if", TokenKind::If}, {"else", TokenKind::Else},
        {"while", TokenKind::While}, {"input", TokenKind::Input}, {"print", TokenKind::Print},
        {"true", TokenKind::True}, {"false", TokenKind::False}
    };
    for (const auto& keyword : keywords) {
        if (name == keyword.spelling) {
            return keyword.kind;
        }
    }
    return TokenKind::Identifier;
}

std::optional<TokenKind> punctuation_token(char ch, std::string_view text, std::size_t& cursor) {
    const auto with_equals = [&](TokenKind single, TokenKind paired) {
        if (cursor < text.size() && text[cursor] == '=') {
            ++cursor;
            return paired;
        }
        return single;
    };
    switch (ch) {
        case '+': return TokenKind::Plus;
        case '-': return TokenKind::Minus;
        case '*': return TokenKind::Star;
        case '/': return TokenKind::Slash;
        case '%': return TokenKind::Percent;
        case '<': return with_equals(TokenKind::Less, TokenKind::LessEqual);
        case '>': return with_equals(TokenKind::Greater, TokenKind::GreaterEqual);
        case '!': return with_equals(TokenKind::Bang, TokenKind::BangEqual);
        case '=': return with_equals(TokenKind::Equal, TokenKind::EqualEqual);
        case '(': return TokenKind::LeftParen;
        case ')': return TokenKind::RightParen;
        case '{': return TokenKind::LeftBrace;
        case '}': return TokenKind::RightBrace;
        case ',': return TokenKind::Comma;
        case ';': return TokenKind::Semicolon;
        default: return std::nullopt;
    }
}

}

LexResult lex(const Source& source) {
    const auto text = source.text();
    LexResult result;
    std::size_t cursor = 0;
    while (cursor < text.size()) {
        const auto begin = cursor;
        const char ch = text[cursor++];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            continue;
        }
        TokenKind kind;
        if (is_name_start(ch)) {
            while (cursor < text.size() && (is_name_start(text[cursor]) || is_digit(text[cursor]))) {
                ++cursor;
            }
            kind = classify_name(text.substr(begin, cursor - begin));
        } else if (is_digit(ch)) {
            while (cursor < text.size() && is_digit(text[cursor])) {
                ++cursor;
            }
            kind = TokenKind::Integer;
        } else if (const auto punctuation = punctuation_token(ch, text, cursor)) {
            kind = *punctuation;
        } else {
            result.diagnostics.push_back({{begin, cursor}, "Unexpected character."});
            continue;
        }
        result.tokens.push_back({kind, {begin, cursor}});
    }
    result.tokens.push_back({TokenKind::EndOfFile, {cursor, cursor}});
    return result;
}

}

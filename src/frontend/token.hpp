#pragma once

#include "core/source.hpp"

namespace cvm {

enum class TokenKind {
    Identifier, Integer,
    Let, If, Else, While, Input, Print, True, False,
    Plus, Minus, Star, Slash, Percent, Bang, BangEqual,
    Less, LessEqual, Greater, GreaterEqual, Equal, EqualEqual,
    LeftParen, RightParen, LeftBrace, RightBrace, Semicolon,
    Comma, Fn, Return, And, Or, EndOfFile
};

struct Token {
    TokenKind kind;
    SourceSpan span;
};

}

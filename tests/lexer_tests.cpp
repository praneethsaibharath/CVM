#include "frontend/lexer.hpp"

#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
using K = cvm::TokenKind;

void check(std::string text, std::span<const cvm::Token> expected,
           std::span<const cvm::SourceSpan> errors = {}) {
    const cvm::Source source(std::move(text));
    const auto result = cvm::lex(source);
    if (result.tokens.size() != expected.size() + 1 || result.diagnostics.size() != errors.size()) {
        throw std::runtime_error("Incorrect token or diagnostic count");
    }
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto& actual = result.tokens[i];
        const auto& want = expected[i];
        if (actual.kind != want.kind || actual.span.begin != want.span.begin ||
            actual.span.end != want.span.end) {
            throw std::runtime_error("Unexpected token at byte " + std::to_string(want.span.begin));
        }
    }
    const auto& eof = result.tokens.back();
    if (eof.kind != K::EndOfFile || eof.span.begin != source.text().size() ||
        eof.span.end != source.text().size()) {
        throw std::runtime_error("Missing final EOF at the source boundary");
    }
    for (std::size_t i = 0; i < errors.size(); ++i) {
        const auto& diagnostic = result.diagnostics[i];
        if (diagnostic.span.begin != errors[i].begin || diagnostic.span.end != errors[i].end ||
            diagnostic.message != "Unexpected character.") {
            throw std::runtime_error("Incorrect lexical diagnostic");
        }
    }
}

void run_tests() {
    check("", {});
    check(" \t\r\n", {});

    const cvm::Token names[] = {
        {K::Let,{0,3}}, {K::If,{4,6}}, {K::Else,{7,11}}, {K::While,{12,17}},
        {K::Input,{18,23}}, {K::Print,{24,29}}, {K::True,{30,34}}, {K::False,{35,40}},
        {K::Identifier,{41,47}}, {K::Identifier,{48,52}}, {K::Identifier,{53,56}}
    };
    check("let if else while input print true false letter _x90 Let", names);
    const cvm::Token symbols[] = {
        {K::Plus,{0,1}}, {K::Minus,{1,2}}, {K::Star,{2,3}}, {K::Slash,{3,4}},
        {K::Less,{4,5}}, {K::LeftParen,{5,6}}, {K::RightParen,{6,7}},
        {K::LeftBrace,{7,8}}, {K::RightBrace,{8,9}}, {K::Semicolon,{9,10}},
        {K::EqualEqual,{10,12}}, {K::Equal,{12,13}}
    };
    check("+-*/<(){};===", symbols);
    const cvm::Token comparisons[] = {
        {K::Bang,{0,1}}, {K::BangEqual,{1,3}}, {K::Equal,{3,4}}, {K::LessEqual,{4,6}},
        {K::GreaterEqual,{6,8}}, {K::Percent,{8,9}}, {K::Greater,{9,10}}
    };
    check("!!==<=>=%>", comparisons);

    const cvm::Token program[] = {
        {K::Let,{0,3}}, {K::Identifier,{4,5}}, {K::Equal,{5,6}}, {K::Minus,{6,7}},
        {K::Integer,{7,10}}, {K::Semicolon,{10,11}}, {K::Print,{13,18}},
        {K::Identifier,{19,20}}, {K::Semicolon,{20,21}}
    };
    check("let x=-007;\r\nprint x;", program);
    const cvm::Source literal("999999999999999999999999999");
    const auto digits = cvm::lex(literal);
    if (digits.tokens.size() != 2 || digits.tokens.front().kind != K::Integer ||
        !digits.diagnostics.empty() || literal.slice(digits.tokens.front().span) != literal.text()) {
        throw std::runtime_error("Integer spelling was not preserved");
    }

    // Neither an embedded NUL nor a non-ASCII byte terminates scanning.
    const cvm::Token recovered[] = {{K::Identifier,{0,1}}, {K::Identifier,{7,8}}};
    const cvm::SourceSpan errors[] = {{3,4}, {4,5}, {5,6}, {6,7}};
    const std::string invalid("x\r\n@?\0\xff" "y", 8);
    check(invalid, recovered, errors);
    const cvm::Source located("x\r\n @");
    const auto result = cvm::lex(located);
    if (result.diagnostics.size() != 1 || cvm::render_diagnostic(located, result.diagnostics[0]) !=
        "2:2: Unexpected character.\n @\n ^\n") {
        throw std::runtime_error("Incorrect rendered lexical error");
    }
}
}

int main() {
    try {
        run_tests();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "PASS: lexer kinds, byte spans, EOF, and diagnostic recovery verified.\n";
}

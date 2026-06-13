#pragma once

#include <string>

namespace js {

enum class TokenType {
    End,
    Identifier,
    Number,
    String,

    Let,
    Const,
    Var,
    Function,
    Return,
    If,
    Else,
    While,
    Do,
    For,
    Switch,
    Case,
    Default,
    Break,
    Continue,
    True,
    False,
    Null,
    Undefined,
    New,

    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    StarStar,
    Bang,
    BangEqual,
    Equal,
    EqualEqual,
    EqualEqualEqual,
    NotEqual,
    NotEqualEqual,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    AmpAmp,
    PipePipe,
    Question,
    Colon,
    Dot,
    Comma,
    Semicolon,
    LParen,
    RParen,
    LBrace,
    RBrace,
    LBracket,
    RBracket,
    Arrow,
    PlusPlus,
    MinusMinus,
    PlusEqual,
    MinusEqual,
    StarEqual,
    SlashEqual,
    PercentEqual,
    DotDotDot,
    Spread
};

struct Token {
    TokenType type = TokenType::End;
    std::string lexeme;
    double number = 0.0;
    int line = 1;
    int column = 1;
};

}  // namespace js

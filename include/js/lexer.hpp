#pragma once

#include "js/token.hpp"

#include <string>
#include <vector>

namespace js {

class Lexer {
public:
    explicit Lexer(std::string source);

    std::vector<Token> tokenize();

private:
    std::string source_;
    size_t start_ = 0;
    size_t current_ = 0;
    int line_ = 1;
    int column_ = 1;

    bool isAtEnd() const;
    char peek() const;
    char peekNext() const;
    char advance();
    bool match(char expected);
    void skipWhitespaceAndComments();
    Token makeToken(TokenType type);
    Token number();
    Token string();
    Token identifier();
    TokenType identifierType(const std::string& text) const;
    void addToken(std::vector<Token>& tokens, Token token);
};

}  // namespace js

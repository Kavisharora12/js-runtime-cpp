#include "js/lexer.hpp"

#include <cctype>
#include <stdexcept>
#include <unordered_map>

namespace js {

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

bool Lexer::isAtEnd() const { return current_ >= source_.size(); }

char Lexer::peek() const {
    if (isAtEnd()) return '\0';
    return source_[current_];
}

char Lexer::peekNext() const {
    if (current_ + 1 >= source_.size()) return '\0';
    return source_[current_ + 1];
}

char Lexer::advance() {
    char c = source_[current_++];
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    return c;
}

bool Lexer::match(char expected) {
    if (isAtEnd() || source_[current_] != expected) return false;
    advance();
    return true;
}

void Lexer::skipWhitespaceAndComments() {
    for (;;) {
        char c = peek();
        if (c == ' ' || c == '\r' || c == '\t' || c == '\n') {
            advance();
        } else if (c == '/' && peekNext() == '/') {
            while (!isAtEnd() && peek() != '\n') advance();
        } else if (c == '/' && peekNext() == '*') {
            advance();
            advance();
            while (!isAtEnd() && !(peek() == '*' && peekNext() == '/')) advance();
            if (!isAtEnd()) {
                advance();
                advance();
            }
        } else {
            break;
        }
    }
}

Token Lexer::makeToken(TokenType type) {
    Token token;
    token.type = type;
    token.lexeme = source_.substr(start_, current_ - start_);
    token.line = line_;
    token.column = column_;
    return token;
}

Token Lexer::number() {
    while (std::isdigit(peek())) advance();
    if (peek() == '.' && std::isdigit(peekNext())) {
        advance();
        while (std::isdigit(peek())) advance();
    }
    Token token = makeToken(TokenType::Number);
    token.number = std::stod(token.lexeme);
    return token;
}

Token Lexer::string() {
    char quote = advance();
    while (!isAtEnd() && peek() != quote) {
        if (peek() == '\\') {
            advance();
            if (!isAtEnd()) advance();
        } else {
            advance();
        }
    }
    if (isAtEnd()) throw std::runtime_error("Unterminated string at line " + std::to_string(line_));
    advance();
    Token token = makeToken(TokenType::String);
    std::string raw = token.lexeme.substr(1, token.lexeme.size() - 2);
    std::string out;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 1 < raw.size()) {
            char esc = raw[++i];
            switch (esc) {
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case '\\': out += '\\'; break;
                case '"': out += '"'; break;
                case '\'': out += '\''; break;
                default: out += esc; break;
            }
        } else {
            out += raw[i];
        }
    }
    token.lexeme = std::move(out);
    return token;
}

TokenType Lexer::identifierType(const std::string& text) const {
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"let", TokenType::Let},       {"const", TokenType::Const},
        {"var", TokenType::Var},       {"function", TokenType::Function},
        {"return", TokenType::Return}, {"if", TokenType::If},
        {"else", TokenType::Else},     {"while", TokenType::While},
        {"do", TokenType::Do},         {"for", TokenType::For},
        {"switch", TokenType::Switch}, {"case", TokenType::Case},
        {"default", TokenType::Default}, {"break", TokenType::Break},
        {"continue", TokenType::Continue}, {"true", TokenType::True},
        {"false", TokenType::False},   {"null", TokenType::Null},
        {"undefined", TokenType::Undefined}, {"new", TokenType::New},
    };
    auto it = keywords.find(text);
    if (it != keywords.end()) return it->second;
    return TokenType::Identifier;
}

Token Lexer::identifier() {
    while (std::isalnum(peek()) || peek() == '_' || peek() == '$') advance();
    Token token = makeToken(TokenType::Identifier);
    token.type = identifierType(token.lexeme);
    return token;
}

void Lexer::addToken(std::vector<Token>& tokens, Token token) {
    tokens.push_back(std::move(token));
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    tokens.reserve(source_.size() / 4 + 8);
    while (!isAtEnd()) {
        skipWhitespaceAndComments();
        if (isAtEnd()) break;
        start_ = current_;
        char c = advance();
        switch (c) {
            case '(': addToken(tokens, makeToken(TokenType::LParen)); break;
            case ')': addToken(tokens, makeToken(TokenType::RParen)); break;
            case '{': addToken(tokens, makeToken(TokenType::LBrace)); break;
            case '}': addToken(tokens, makeToken(TokenType::RBrace)); break;
            case '[': addToken(tokens, makeToken(TokenType::LBracket)); break;
            case ']': addToken(tokens, makeToken(TokenType::RBracket)); break;
            case ',': addToken(tokens, makeToken(TokenType::Comma)); break;
            case ';': addToken(tokens, makeToken(TokenType::Semicolon)); break;
            case '+':
                if (match('+')) addToken(tokens, makeToken(TokenType::PlusPlus));
                else if (match('=')) addToken(tokens, makeToken(TokenType::PlusEqual));
                else addToken(tokens, makeToken(TokenType::Plus));
                break;
            case '-':
                if (match('-')) addToken(tokens, makeToken(TokenType::MinusMinus));
                else if (match('=')) addToken(tokens, makeToken(TokenType::MinusEqual));
                else addToken(tokens, makeToken(TokenType::Minus));
                break;
            case '*':
                if (match('*')) {
                    if (match('=')) addToken(tokens, makeToken(TokenType::StarEqual));
                    else addToken(tokens, makeToken(TokenType::StarStar));
                } else if (match('=')) addToken(tokens, makeToken(TokenType::StarEqual));
                else addToken(tokens, makeToken(TokenType::Star));
                break;
            case '/':
                if (match('=')) addToken(tokens, makeToken(TokenType::SlashEqual));
                else addToken(tokens, makeToken(TokenType::Slash));
                break;
            case '%':
                if (match('=')) addToken(tokens, makeToken(TokenType::PercentEqual));
                else addToken(tokens, makeToken(TokenType::Percent));
                break;
            case '!':
                if (match('=')) {
                    if (match('=')) addToken(tokens, makeToken(TokenType::NotEqualEqual));
                    else addToken(tokens, makeToken(TokenType::NotEqual));
                } else addToken(tokens, makeToken(TokenType::Bang));
                break;
            case '=':
                if (match('=')) {
                    if (match('=')) addToken(tokens, makeToken(TokenType::EqualEqualEqual));
                    else addToken(tokens, makeToken(TokenType::EqualEqual));
                } else if (match('>')) addToken(tokens, makeToken(TokenType::Arrow));
                else addToken(tokens, makeToken(TokenType::Equal));
                break;
            case '<':
                if (match('=')) addToken(tokens, makeToken(TokenType::LessEqual));
                else addToken(tokens, makeToken(TokenType::Less));
                break;
            case '>':
                if (match('=')) addToken(tokens, makeToken(TokenType::GreaterEqual));
                else addToken(tokens, makeToken(TokenType::Greater));
                break;
            case '&':
                if (match('&')) addToken(tokens, makeToken(TokenType::AmpAmp));
                else throw std::runtime_error("Unexpected character '&'");
                break;
            case '|':
                if (match('|')) addToken(tokens, makeToken(TokenType::PipePipe));
                else throw std::runtime_error("Unexpected character '|'");
                break;
            case '?':
                if (match('?')) throw std::runtime_error("Nullish coalescing not supported");
                addToken(tokens, makeToken(TokenType::Question));
                break;
            case ':': addToken(tokens, makeToken(TokenType::Colon)); break;
            case '.':
                if (match('.') && match('.')) addToken(tokens, makeToken(TokenType::DotDotDot));
                else addToken(tokens, makeToken(TokenType::Dot));
                break;
            case '"':
            case '\'':
                current_--;
                addToken(tokens, string());
                break;
            default:
                if (std::isdigit(c)) {
                    current_--;
                    addToken(tokens, number());
                } else if (std::isalpha(c) || c == '_' || c == '$') {
                    current_--;
                    addToken(tokens, identifier());
                } else {
                    throw std::runtime_error(std::string("Unexpected character: ") + c);
                }
        }
    }
    Token endToken;
    endToken.type = TokenType::End;
    tokens.push_back(endToken);
    return tokens;
}

}  // namespace js

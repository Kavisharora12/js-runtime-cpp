#pragma once

#include "js/ast.hpp"
#include "js/token.hpp"

#include <memory>
#include <string>
#include <vector>

namespace js {

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    std::shared_ptr<Program> parse();

private:
    std::vector<Token> tokens_;
    size_t current_ = 0;

    Token& peek();
    const Token& peek() const;
    Token& previous();
    Token& advance();
    bool isAtEnd() const;
    bool check(TokenType type) const;
    bool match(std::initializer_list<TokenType> types);
    Token consume(TokenType type, const std::string& message);

    std::shared_ptr<Stmt> statement();
    std::shared_ptr<Stmt> blockStatement();
    std::shared_ptr<Stmt> varDeclaration();
    std::shared_ptr<Stmt> ifStatement();
    std::shared_ptr<Stmt> whileStatement();
    std::shared_ptr<Stmt> doWhileStatement();
    std::shared_ptr<Stmt> forStatement();
    std::shared_ptr<Stmt> switchStatement();
    std::shared_ptr<Stmt> returnStatement();
    std::shared_ptr<Stmt> functionDeclaration(bool isArrow = false);
    std::shared_ptr<Stmt> expressionStatement();

    std::shared_ptr<Expr> expression();
    std::shared_ptr<Expr> assignment();
    std::shared_ptr<Expr> ternary();
    std::shared_ptr<Expr> logicalOr();
    std::shared_ptr<Expr> logicalAnd();
    std::shared_ptr<Expr> equality();
    std::shared_ptr<Expr> comparison();
    std::shared_ptr<Expr> addition();
    std::shared_ptr<Expr> multiplication();
    std::shared_ptr<Expr> exponentiation();
    std::shared_ptr<Expr> unary();
    std::shared_ptr<Expr> postfix();
    std::shared_ptr<Expr> call();
    std::shared_ptr<Expr> primary();

    std::shared_ptr<Expr> finishCall(std::shared_ptr<Expr> callee);
    std::shared_ptr<Expr> finishMember(std::shared_ptr<Expr> object);
    std::shared_ptr<BlockStmt> blockBody();
    std::shared_ptr<FunctionExpr> functionExpression(bool isArrow);
    std::vector<std::string> parameters();

    [[noreturn]] void error(const Token& token, const std::string& message);
};

}  // namespace js

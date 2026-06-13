#pragma once

#include "js/token.hpp"
#include "js/value.hpp"

#include <memory>
#include <string>
#include <vector>

namespace js {

enum class BinOp {
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Pow,
    Eq,
    NotEq,
    StrictEq,
    StrictNotEq,
    Less,
    LessEq,
    Greater,
    GreaterEq,
    And,
    Or
};

enum class UnOp { Neg, Not, Plus, PreInc, PreDec, PostInc, PostDec, Typeof };

struct Expr;
struct Stmt;

struct Program {
    std::vector<std::shared_ptr<Stmt>> body;
};

struct BlockStmt {
    std::vector<std::shared_ptr<Stmt>> statements;
};

struct VarDeclStmt {
    bool isConst = false;
    std::string name;
    std::shared_ptr<Expr> initializer;
};

struct ExprStmt {
    std::shared_ptr<Expr> expression;
};

struct IfStmt {
    std::shared_ptr<Expr> condition;
    std::shared_ptr<Stmt> thenBranch;
    std::shared_ptr<Stmt> elseBranch;
};

struct WhileStmt {
    std::shared_ptr<Expr> condition;
    std::shared_ptr<Stmt> body;
};

struct DoWhileStmt {
    std::shared_ptr<Stmt> body;
    std::shared_ptr<Expr> condition;
};

struct ForStmt {
    std::shared_ptr<Stmt> init;
    std::shared_ptr<Expr> condition;
    std::shared_ptr<Expr> increment;
    std::shared_ptr<Stmt> body;
};

struct SwitchCase {
    std::shared_ptr<Expr> test;
    std::vector<std::shared_ptr<Stmt>> statements;
};

struct SwitchStmt {
    std::shared_ptr<Expr> discriminant;
    std::vector<SwitchCase> cases;
    std::vector<std::shared_ptr<Stmt>> defaultCases;
};

struct ReturnStmt {
    std::shared_ptr<Expr> value;
};

struct BreakStmt {};
struct ContinueStmt {};

struct FunctionDeclStmt {
    std::string name;
    std::vector<std::string> params;
    std::shared_ptr<BlockStmt> body;
    bool isArrow = false;
};

struct Expr {
    virtual ~Expr() = default;
};

struct LiteralExpr : Expr {
    Value value;
    explicit LiteralExpr(Value v) : value(std::move(v)) {}
};

struct IdentifierExpr : Expr {
    std::string name;
    explicit IdentifierExpr(std::string n) : name(std::move(n)) {}
};

struct BinaryExpr : Expr {
    BinOp op;
    std::shared_ptr<Expr> left;
    std::shared_ptr<Expr> right;
};

struct UnaryExpr : Expr {
    UnOp op;
    std::shared_ptr<Expr> expr;
};

struct AssignExpr : Expr {
    std::shared_ptr<Expr> target;
    TokenType op;
    std::shared_ptr<Expr> value;
};

struct CallExpr : Expr {
    std::shared_ptr<Expr> callee;
    std::vector<std::shared_ptr<Expr>> args;
};

struct MemberExpr : Expr {
    std::shared_ptr<Expr> object;
    std::string property;
    bool computed = false;
    std::shared_ptr<Expr> computedKey;
};

struct ArrayExpr : Expr {
    std::vector<std::shared_ptr<Expr>> elements;
    std::vector<bool> isSpread;
};

struct ObjectProp {
    std::string key;
    std::shared_ptr<Expr> keyExpr;
    std::shared_ptr<Expr> value;
    bool computed = false;
};

struct ObjectExpr : Expr {
    std::vector<ObjectProp> properties;
};

struct FunctionExpr : Expr {
    std::string name;
    std::vector<std::string> params;
    std::shared_ptr<BlockStmt> body;
    bool isArrow = false;
};

struct TernaryExpr : Expr {
    std::shared_ptr<Expr> condition;
    std::shared_ptr<Expr> thenExpr;
    std::shared_ptr<Expr> elseExpr;
};

struct NewExpr : Expr {
    std::shared_ptr<Expr> callee;
    std::vector<std::shared_ptr<Expr>> args;
};

struct Stmt {
    virtual ~Stmt() = default;
};

struct BlockStmtNode : Stmt {
    BlockStmt block;
};

struct VarDeclStmtNode : Stmt {
    VarDeclStmt decl;
};

struct ExprStmtNode : Stmt {
    ExprStmt stmt;
};

struct IfStmtNode : Stmt {
    IfStmt stmt;
};

struct WhileStmtNode : Stmt {
    WhileStmt stmt;
};

struct DoWhileStmtNode : Stmt {
    DoWhileStmt stmt;
};

struct ForStmtNode : Stmt {
    ForStmt stmt;
};

struct SwitchStmtNode : Stmt {
    SwitchStmt stmt;
};

struct ReturnStmtNode : Stmt {
    ReturnStmt stmt;
};

struct BreakStmtNode : Stmt {};
struct ContinueStmtNode : Stmt {};

struct FunctionDeclStmtNode : Stmt {
    FunctionDeclStmt decl;
};

}  // namespace js

#include "js/parser.hpp"

#include <stdexcept>

namespace js {

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

Token& Parser::peek() { return tokens_[current_]; }
const Token& Parser::peek() const { return tokens_[current_]; }
Token& Parser::previous() { return tokens_[current_ - 1]; }

Token& Parser::advance() {
    if (!isAtEnd()) current_++;
    return previous();
}

bool Parser::isAtEnd() const { return peek().type == TokenType::End; }

bool Parser::check(TokenType type) const {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

Token Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    error(peek(), message);
}

[[noreturn]] void Parser::error(const Token& token, const std::string& message) {
    throw std::runtime_error("Parse error at line " + std::to_string(token.line) + ": " + message);
}

std::shared_ptr<Program> Parser::parse() {
    auto program = std::make_shared<Program>();
    while (!isAtEnd()) {
        program->body.push_back(statement());
    }
    return program;
}

std::shared_ptr<Stmt> Parser::statement() {
    if (match({TokenType::Let, TokenType::Const, TokenType::Var})) return varDeclaration();
    if (match({TokenType::Function})) return functionDeclaration(false);
    if (match({TokenType::If})) return ifStatement();
    if (match({TokenType::While})) return whileStatement();
    if (match({TokenType::Do})) return doWhileStatement();
    if (match({TokenType::For})) return forStatement();
    if (match({TokenType::Switch})) return switchStatement();
    if (match({TokenType::Return})) return returnStatement();
    if (match({TokenType::Break})) {
        auto node = std::make_shared<BreakStmtNode>();
        consume(TokenType::Semicolon, "Expected ';' after break.");
        return node;
    }
    if (match({TokenType::Continue})) {
        auto node = std::make_shared<ContinueStmtNode>();
        consume(TokenType::Semicolon, "Expected ';' after continue.");
        return node;
    }
    if (match({TokenType::LBrace})) return blockStatement();
    return expressionStatement();
}

std::shared_ptr<BlockStmt> Parser::blockBody() {
    auto block = std::make_shared<BlockStmt>();
    while (!check(TokenType::RBrace) && !isAtEnd()) {
        block->statements.push_back(statement());
    }
    consume(TokenType::RBrace, "Expected '}' after block.");
    return block;
}

std::shared_ptr<Stmt> Parser::blockStatement() {
    auto node = std::make_shared<BlockStmtNode>();
    node->block = *blockBody();
    return node;
}

std::shared_ptr<Stmt> Parser::varDeclaration() {
    TokenType kind = previous().type;
    Token name = consume(TokenType::Identifier, "Expected variable name.");
    auto node = std::make_shared<VarDeclStmtNode>();
    node->decl.isConst = (kind == TokenType::Const);
    node->decl.name = name.lexeme;
    if (match({TokenType::Equal})) {
        node->decl.initializer = expression();
    }
    consume(TokenType::Semicolon, "Expected ';' after variable declaration.");
    return node;
}

std::vector<std::string> Parser::parameters() {
    std::vector<std::string> params;
    if (!check(TokenType::RParen)) {
        do {
            params.push_back(consume(TokenType::Identifier, "Expected parameter name.").lexeme);
        } while (match({TokenType::Comma}));
    }
    return params;
}

std::shared_ptr<Stmt> Parser::functionDeclaration(bool) {
    Token name = consume(TokenType::Identifier, "Expected function name.");
    consume(TokenType::LParen, "Expected '(' after function name.");
    auto params = parameters();
    consume(TokenType::RParen, "Expected ')' after parameters.");
    consume(TokenType::LBrace, "Expected '{' before function body.");
    auto body = blockBody();
    auto node = std::make_shared<FunctionDeclStmtNode>();
    node->decl.name = name.lexeme;
    node->decl.params = std::move(params);
    node->decl.body = body;
    return node;
}

std::shared_ptr<FunctionExpr> Parser::functionExpression(bool isArrow) {
    auto fn = std::make_shared<FunctionExpr>();
    fn->isArrow = isArrow;
    if (!isArrow && check(TokenType::Identifier)) {
        fn->name = advance().lexeme;
    }
    consume(TokenType::LParen, "Expected '(' after function.");
    fn->params = parameters();
    consume(TokenType::RParen, "Expected ')' after parameters.");
    if (isArrow) {
        consume(TokenType::Arrow, "Expected '=>' in arrow function.");
        if (match({TokenType::LBrace})) {
            fn->body = blockBody();
        } else {
            fn->body = std::make_shared<BlockStmt>();
            auto ret = std::make_shared<ReturnStmtNode>();
            ret->stmt.value = expression();
            fn->body->statements.push_back(ret);
        }
    } else {
        consume(TokenType::LBrace, "Expected '{' before function body.");
        fn->body = blockBody();
    }
    return fn;
}

std::shared_ptr<Stmt> Parser::ifStatement() {
    consume(TokenType::LParen, "Expected '(' after 'if'.");
    auto condition = expression();
    consume(TokenType::RParen, "Expected ')' after if condition.");
    auto thenBranch = statement();
    std::shared_ptr<Stmt> elseBranch;
    if (match({TokenType::Else})) elseBranch = statement();
    auto node = std::make_shared<IfStmtNode>();
    node->stmt.condition = condition;
    node->stmt.thenBranch = thenBranch;
    node->stmt.elseBranch = elseBranch;
    return node;
}

std::shared_ptr<Stmt> Parser::whileStatement() {
    consume(TokenType::LParen, "Expected '(' after 'while'.");
    auto condition = expression();
    consume(TokenType::RParen, "Expected ')' after condition.");
    auto body = statement();
    auto node = std::make_shared<WhileStmtNode>();
    node->stmt.condition = condition;
    node->stmt.body = body;
    return node;
}

std::shared_ptr<Stmt> Parser::doWhileStatement() {
    auto body = statement();
    consume(TokenType::While, "Expected 'while' after do body.");
    consume(TokenType::LParen, "Expected '(' after 'while'.");
    auto condition = expression();
    consume(TokenType::RParen, "Expected ')' after condition.");
    consume(TokenType::Semicolon, "Expected ';' after do-while.");
    auto node = std::make_shared<DoWhileStmtNode>();
    node->stmt.body = body;
    node->stmt.condition = condition;
    return node;
}

std::shared_ptr<Stmt> Parser::forStatement() {
    consume(TokenType::LParen, "Expected '(' after 'for'.");
    std::shared_ptr<Stmt> init;
    if (match({TokenType::Semicolon})) {
        init = nullptr;
    } else if (match({TokenType::Let, TokenType::Const, TokenType::Var})) {
        init = varDeclaration();
    } else {
        init = expressionStatement();
    }

    std::shared_ptr<Expr> condition;
    if (!check(TokenType::Semicolon)) condition = expression();
    consume(TokenType::Semicolon, "Expected ';' after loop condition.");

    std::shared_ptr<Expr> increment;
    if (!check(TokenType::RParen)) increment = expression();
    consume(TokenType::RParen, "Expected ')' after for clauses.");

    auto body = statement();
    auto node = std::make_shared<ForStmtNode>();
    node->stmt.init = init;
    node->stmt.condition = condition;
    node->stmt.increment = increment;
    node->stmt.body = body;
    return node;
}

std::shared_ptr<Stmt> Parser::switchStatement() {
    consume(TokenType::LParen, "Expected '(' after 'switch'.");
    auto discriminant = expression();
    consume(TokenType::RParen, "Expected ')' after switch expression.");
    consume(TokenType::LBrace, "Expected '{' before switch cases.");

    auto node = std::make_shared<SwitchStmtNode>();
    node->stmt.discriminant = discriminant;

    while (!check(TokenType::RBrace) && !isAtEnd()) {
        if (match({TokenType::Case})) {
            SwitchCase sc;
            sc.test = expression();
            consume(TokenType::Colon, "Expected ':' after case.");
            while (!check(TokenType::Case) && !check(TokenType::Default) &&
                   !check(TokenType::RBrace) && !isAtEnd()) {
                sc.statements.push_back(statement());
            }
            node->stmt.cases.push_back(std::move(sc));
        } else if (match({TokenType::Default})) {
            consume(TokenType::Colon, "Expected ':' after default.");
            while (!check(TokenType::RBrace) && !isAtEnd()) {
                node->stmt.defaultCases.push_back(statement());
            }
        } else {
            error(peek(), "Expected 'case' or 'default'.");
        }
    }
    consume(TokenType::RBrace, "Expected '}' after switch.");
    return node;
}

std::shared_ptr<Stmt> Parser::returnStatement() {
    auto node = std::make_shared<ReturnStmtNode>();
    if (!check(TokenType::Semicolon)) node->stmt.value = expression();
    consume(TokenType::Semicolon, "Expected ';' after return.");
    return node;
}

std::shared_ptr<Stmt> Parser::expressionStatement() {
    auto expr = expression();
    consume(TokenType::Semicolon, "Expected ';' after expression.");
    auto node = std::make_shared<ExprStmtNode>();
    node->stmt.expression = expr;
    return node;
}

std::shared_ptr<Expr> Parser::expression() { return assignment(); }

std::shared_ptr<Expr> Parser::assignment() {
    auto expr = ternary();
    if (match({TokenType::Equal, TokenType::PlusEqual, TokenType::MinusEqual,
               TokenType::StarEqual, TokenType::SlashEqual, TokenType::PercentEqual})) {
        Token op = previous();
        auto value = assignment();
        auto assign = std::make_shared<AssignExpr>();
        assign->target = expr;
        assign->op = op.type;
        assign->value = value;
        return assign;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::ternary() {
    auto expr = logicalOr();
    if (match({TokenType::Question})) {
        auto thenExpr = expression();
        consume(TokenType::Colon, "Expected ':' in ternary.");
        auto elseExpr = ternary();
        auto node = std::make_shared<TernaryExpr>();
        node->condition = expr;
        node->thenExpr = thenExpr;
        node->elseExpr = elseExpr;
        return node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::logicalOr() {
    auto expr = logicalAnd();
    while (match({TokenType::PipePipe})) {
        auto node = std::make_shared<BinaryExpr>();
        node->op = BinOp::Or;
        node->left = expr;
        node->right = logicalAnd();
        expr = node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::logicalAnd() {
    auto expr = equality();
    while (match({TokenType::AmpAmp})) {
        auto node = std::make_shared<BinaryExpr>();
        node->op = BinOp::And;
        node->left = expr;
        node->right = equality();
        expr = node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::equality() {
    auto expr = comparison();
    while (match({TokenType::EqualEqualEqual, TokenType::NotEqualEqual,
                  TokenType::EqualEqual, TokenType::NotEqual})) {
        Token op = previous();
        auto node = std::make_shared<BinaryExpr>();
        if (op.type == TokenType::EqualEqualEqual) node->op = BinOp::StrictEq;
        else if (op.type == TokenType::NotEqualEqual) node->op = BinOp::StrictNotEq;
        else if (op.type == TokenType::EqualEqual) node->op = BinOp::Eq;
        else node->op = BinOp::NotEq;
        node->left = expr;
        node->right = comparison();
        expr = node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::comparison() {
    auto expr = addition();
    while (match({TokenType::Greater, TokenType::GreaterEqual, TokenType::Less,
                  TokenType::LessEqual})) {
        Token op = previous();
        auto node = std::make_shared<BinaryExpr>();
        if (op.type == TokenType::Greater) node->op = BinOp::Greater;
        else if (op.type == TokenType::GreaterEqual) node->op = BinOp::GreaterEq;
        else if (op.type == TokenType::Less) node->op = BinOp::Less;
        else node->op = BinOp::LessEq;
        node->left = expr;
        node->right = addition();
        expr = node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::addition() {
    auto expr = multiplication();
    while (match({TokenType::Plus, TokenType::Minus})) {
        Token op = previous();
        auto node = std::make_shared<BinaryExpr>();
        node->op = (op.type == TokenType::Plus) ? BinOp::Add : BinOp::Sub;
        node->left = expr;
        node->right = multiplication();
        expr = node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::multiplication() {
    auto expr = exponentiation();
    while (match({TokenType::Star, TokenType::Slash, TokenType::Percent})) {
        Token op = previous();
        auto node = std::make_shared<BinaryExpr>();
        if (op.type == TokenType::Star) node->op = BinOp::Mul;
        else if (op.type == TokenType::Slash) node->op = BinOp::Div;
        else node->op = BinOp::Mod;
        node->left = expr;
        node->right = exponentiation();
        expr = node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::exponentiation() {
    auto expr = unary();
    if (match({TokenType::StarStar})) {
        auto node = std::make_shared<BinaryExpr>();
        node->op = BinOp::Pow;
        node->left = expr;
        node->right = exponentiation();
        return node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::unary() {
    if (match({TokenType::Bang, TokenType::Minus, TokenType::Plus, TokenType::PlusPlus,
               TokenType::MinusMinus})) {
        Token op = previous();
        auto right = unary();
        auto node = std::make_shared<UnaryExpr>();
        if (op.type == TokenType::Bang) node->op = UnOp::Not;
        else if (op.type == TokenType::Minus) node->op = UnOp::Neg;
        else if (op.type == TokenType::Plus) node->op = UnOp::Plus;
        else if (op.type == TokenType::PlusPlus) node->op = UnOp::PreInc;
        else node->op = UnOp::PreDec;
        node->expr = right;
        return node;
    }
    return postfix();
}

std::shared_ptr<Expr> Parser::postfix() {
    auto expr = call();
    while (match({TokenType::PlusPlus, TokenType::MinusMinus})) {
        Token op = previous();
        auto node = std::make_shared<UnaryExpr>();
        node->op = (op.type == TokenType::PlusPlus) ? UnOp::PostInc : UnOp::PostDec;
        node->expr = expr;
        expr = node;
    }
    return expr;
}

std::shared_ptr<Expr> Parser::call() {
    auto expr = primary();
    for (;;) {
        if (match({TokenType::LParen})) {
            expr = finishCall(expr);
        } else if (match({TokenType::Dot})) {
            expr = finishMember(expr);
        } else if (match({TokenType::LBracket})) {
            auto key = expression();
            consume(TokenType::RBracket, "Expected ']' after computed member.");
            auto member = std::make_shared<MemberExpr>();
            member->object = expr;
            member->computed = true;
            member->computedKey = key;
            expr = member;
        } else {
            break;
        }
    }
    return expr;
}

std::shared_ptr<Expr> Parser::finishCall(std::shared_ptr<Expr> callee) {
    auto call = std::make_shared<CallExpr>();
    call->callee = callee;
    if (!check(TokenType::RParen)) {
        do {
            if (match({TokenType::DotDotDot})) {
                throw std::runtime_error("Spread in calls not yet at this position");
            }
            call->args.push_back(expression());
        } while (match({TokenType::Comma}));
    }
    consume(TokenType::RParen, "Expected ')' after arguments.");
    return call;
}

std::shared_ptr<Expr> Parser::finishMember(std::shared_ptr<Expr> object) {
    Token name = consume(TokenType::Identifier, "Expected property name.");
    auto member = std::make_shared<MemberExpr>();
    member->object = object;
    member->property = name.lexeme;
    return member;
}

std::shared_ptr<Expr> Parser::primary() {
    if (match({TokenType::False})) return std::make_shared<LiteralExpr>(Value::makeBool(false));
    if (match({TokenType::True})) return std::make_shared<LiteralExpr>(Value::makeBool(true));
    if (match({TokenType::Null})) return std::make_shared<LiteralExpr>(Value::makeNull());
    if (match({TokenType::Undefined})) return std::make_shared<LiteralExpr>(Value::makeUndefined());
    if (match({TokenType::Number})) {
        return std::make_shared<LiteralExpr>(Value::makeNumber(previous().number));
    }
    if (match({TokenType::String})) {
        return std::make_shared<LiteralExpr>(Value::makeString(previous().lexeme));
    }
    if (match({TokenType::Identifier})) {
        std::string name = previous().lexeme;
        if (match({TokenType::Arrow})) {
            auto fn = std::make_shared<FunctionExpr>();
            fn->isArrow = true;
            fn->params.push_back(name);
            if (match({TokenType::LBrace})) {
                fn->body = blockBody();
            } else {
                fn->body = std::make_shared<BlockStmt>();
                auto ret = std::make_shared<ReturnStmtNode>();
                ret->stmt.value = expression();
                fn->body->statements.push_back(ret);
            }
            return fn;
        }
        return std::make_shared<IdentifierExpr>(name);
    }
    if (match({TokenType::LParen})) {
        if (check(TokenType::RParen) || check(TokenType::Identifier)) {
            size_t saved = current_;
            std::vector<std::string> params;
            try {
                if (!check(TokenType::RParen)) {
                    do {
                        params.push_back(consume(TokenType::Identifier, "Expected parameter name.").lexeme);
                    } while (match({TokenType::Comma}));
                }
                consume(TokenType::RParen, "Expected ')' after parameters.");
                if (match({TokenType::Arrow})) {
                    auto fn = std::make_shared<FunctionExpr>();
                    fn->isArrow = true;
                    fn->params = std::move(params);
                    if (match({TokenType::LBrace})) {
                        fn->body = blockBody();
                    } else {
                        fn->body = std::make_shared<BlockStmt>();
                        auto ret = std::make_shared<ReturnStmtNode>();
                        ret->stmt.value = expression();
                        fn->body->statements.push_back(ret);
                    }
                    return fn;
                }
            } catch (...) {
                current_ = saved;
            }
        }
        auto expr = expression();
        consume(TokenType::RParen, "Expected ')' after expression.");
        return expr;
    }
    if (match({TokenType::LBracket})) {
        auto arr = std::make_shared<ArrayExpr>();
        if (!check(TokenType::RBracket)) {
            do {
                if (match({TokenType::DotDotDot})) {
                    arr->isSpread.push_back(true);
                    arr->elements.push_back(expression());
                } else {
                    arr->isSpread.push_back(false);
                    arr->elements.push_back(expression());
                }
            } while (match({TokenType::Comma}));
        }
        consume(TokenType::RBracket, "Expected ']' after array.");
        return arr;
    }
    if (match({TokenType::LBrace})) {
        auto obj = std::make_shared<ObjectExpr>();
        if (!check(TokenType::RBrace)) {
            do {
                ObjectProp prop;
                if (match({TokenType::Identifier, TokenType::String})) {
                    prop.key = previous().lexeme;
                    consume(TokenType::Colon, "Expected ':' after key.");
                    prop.value = expression();
                    obj->properties.push_back(prop);
                } else if (match({TokenType::LBracket})) {
                    prop.computed = true;
                    prop.keyExpr = expression();
                    consume(TokenType::RBracket, "Expected ']' after computed key.");
                    consume(TokenType::Colon, "Expected ':' after key.");
                    prop.value = expression();
                    obj->properties.push_back(prop);
                } else {
                    error(peek(), "Expected property name.");
                }
            } while (match({TokenType::Comma}));
        }
        consume(TokenType::RBrace, "Expected '}' after object.");
        return obj;
    }
    if (match({TokenType::Function})) {
        return functionExpression(false);
    }
    if (match({TokenType::New})) {
        auto callee = primary();
        consume(TokenType::LParen, "Expected '(' after new.");
        auto newExpr = std::make_shared<NewExpr>();
        newExpr->callee = callee;
        if (!check(TokenType::RParen)) {
            do {
                newExpr->args.push_back(expression());
            } while (match({TokenType::Comma}));
        }
        consume(TokenType::RParen, "Expected ')' after constructor args.");
        return newExpr;
    }

    error(peek(), "Expected expression.");
}

}  // namespace js

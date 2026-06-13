#include "js/interpreter.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

namespace js {

static Value requireArray(const Value& v, const char* op) {
    if (v.type != ValueType::Array) throw std::runtime_error(std::string("TypeError: ") + op);
    return v;
}

static Value requireString(const Value& v, const char* op) {
    if (v.type != ValueType::String) throw std::runtime_error(std::string("TypeError: ") + op);
    return v;
}

Interpreter::Interpreter() {
    globalEnv = std::make_shared<Environment>();
    currentEnv = globalEnv;
    setupGlobals();
}

void Interpreter::setupGlobals() {
    auto console = Value::makeObject();
    console.object->properties["log"] = Value::makeNative(
        [](Interpreter& interp, const Value&, const std::vector<Value>& args) -> Value {
            for (size_t i = 0; i < args.size(); ++i) {
                if (i > 0) std::cout << ' ';
                std::cout << args[i].toString();
            }
            std::cout << '\n';
            return Value::makeUndefined();
        },
        "log");
    globalEnv->define("console", console);

    auto math = Value::makeObject();
    math.object->properties["PI"] = Value::makeNumber(3.141592653589793);
    math.object->properties["E"] = Value::makeNumber(2.718281828459045);
    math.object->properties["abs"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            double n = args.empty() ? std::nan("") : args[0].toNumber();
            return Value::makeNumber(std::abs(n));
        },
        "abs");
    math.object->properties["floor"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            double n = args.empty() ? std::nan("") : args[0].toNumber();
            return Value::makeNumber(std::floor(n));
        },
        "floor");
    math.object->properties["ceil"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            double n = args.empty() ? std::nan("") : args[0].toNumber();
            return Value::makeNumber(std::ceil(n));
        },
        "ceil");
    math.object->properties["round"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            double n = args.empty() ? std::nan("") : args[0].toNumber();
            return Value::makeNumber(std::round(n));
        },
        "round");
    math.object->properties["max"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            if (args.empty()) return Value::makeNumber(-INFINITY);
            double m = args[0].toNumber();
            for (size_t i = 1; i < args.size(); ++i) m = std::max(m, args[i].toNumber());
            return Value::makeNumber(m);
        },
        "max");
    math.object->properties["min"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            if (args.empty()) return Value::makeNumber(INFINITY);
            double m = args[0].toNumber();
            for (size_t i = 1; i < args.size(); ++i) m = std::min(m, args[i].toNumber());
            return Value::makeNumber(m);
        },
        "min");
    math.object->properties["pow"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            double a = args.size() > 0 ? args[0].toNumber() : std::nan("");
            double b = args.size() > 1 ? args[1].toNumber() : std::nan("");
            return Value::makeNumber(std::pow(a, b));
        },
        "pow");
    math.object->properties["sqrt"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>& args) -> Value {
            double n = args.empty() ? std::nan("") : args[0].toNumber();
            return Value::makeNumber(std::sqrt(n));
        },
        "sqrt");
    math.object->properties["random"] = Value::makeNative(
        [](Interpreter&, const Value&, const std::vector<Value>&) -> Value {
            static thread_local std::mt19937 rng(
                static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
            std::uniform_real_distribution<double> dist(0.0, 1.0);
            return Value::makeNumber(dist(rng));
        },
        "random");
    globalEnv->define("Math", math);

    globalEnv->define("Date", Value::makeNative(
        [](Interpreter& interp, const Value&, const std::vector<Value>& args) -> Value {
            return createDateObject(args);
        },
        "Date"));
}

void Interpreter::execute(const Program& program) {
    for (const auto& stmt : program.body) {
        executeStmt(*stmt);
    }
}

void Interpreter::executeBlock(const BlockStmt& block, std::shared_ptr<Environment> env) {
    auto previous = currentEnv;
    currentEnv = std::move(env);
    try {
        for (const auto& stmt : block.statements) {
            executeStmt(*stmt);
        }
    } catch (...) {
        currentEnv = previous;
        throw;
    }
    currentEnv = previous;
}

void Interpreter::executeStmt(const Stmt& stmt) {
    if (auto* node = dynamic_cast<const BlockStmtNode*>(&stmt)) {
        auto env = std::make_shared<Environment>(currentEnv);
        executeBlock(node->block, env);
    } else if (auto* node = dynamic_cast<const VarDeclStmtNode*>(&stmt)) {
        Value value = Value::makeUndefined();
        if (node->decl.initializer) value = evaluate(*node->decl.initializer);
        currentEnv->define(node->decl.name, value, node->decl.isConst);
    } else if (auto* node = dynamic_cast<const ExprStmtNode*>(&stmt)) {
        evaluate(*node->stmt.expression);
    } else if (auto* node = dynamic_cast<const IfStmtNode*>(&stmt)) {
        if (evaluate(*node->stmt.condition).isTruthy()) {
            executeStmt(*node->stmt.thenBranch);
        } else if (node->stmt.elseBranch) {
            executeStmt(*node->stmt.elseBranch);
        }
    } else if (auto* node = dynamic_cast<const WhileStmtNode*>(&stmt)) {
        while (evaluate(*node->stmt.condition).isTruthy()) {
            try {
                executeStmt(*node->stmt.body);
            } catch (const ContinueSignal&) {
                continue;
            } catch (const BreakSignal&) {
                break;
            }
        }
    } else if (auto* node = dynamic_cast<const DoWhileStmtNode*>(&stmt)) {
        do {
            try {
                executeStmt(*node->stmt.body);
            } catch (const ContinueSignal&) {
                // continue to condition
            } catch (const BreakSignal&) {
                break;
            }
        } while (evaluate(*node->stmt.condition).isTruthy());
    } else if (auto* node = dynamic_cast<const ForStmtNode*>(&stmt)) {
        auto env = std::make_shared<Environment>(currentEnv);
        auto previous = currentEnv;
        currentEnv = env;
        if (node->stmt.init) executeStmt(*node->stmt.init);
        while (!node->stmt.condition || evaluate(*node->stmt.condition).isTruthy()) {
            try {
                executeStmt(*node->stmt.body);
            } catch (const ContinueSignal&) {
                if (node->stmt.increment) evaluate(*node->stmt.increment);
                continue;
            } catch (const BreakSignal&) {
                break;
            }
            if (node->stmt.increment) evaluate(*node->stmt.increment);
        }
        currentEnv = previous;
    } else if (auto* node = dynamic_cast<const SwitchStmtNode*>(&stmt)) {
        Value disc = evaluate(*node->stmt.discriminant);
        bool matched = false;
        bool executing = false;
        for (const auto& c : node->stmt.cases) {
            if (!executing && evaluate(*c.test).strictEquals(disc)) executing = true;
            if (executing) {
                matched = true;
                for (const auto& s : c.statements) {
                    try {
                        executeStmt(*s);
                    } catch (const BreakSignal&) {
                        goto switch_done;
                    }
                }
            }
        }
        if (!matched) {
            for (const auto& s : node->stmt.defaultCases) {
                try {
                    executeStmt(*s);
                } catch (const BreakSignal&) {
                    break;
                }
            }
        }
    switch_done:;
    } else if (auto* node = dynamic_cast<const ReturnStmtNode*>(&stmt)) {
        Value val = Value::makeUndefined();
        if (node->stmt.value) val = evaluate(*node->stmt.value);
        throw ReturnSignal(val);
    } else if (dynamic_cast<const BreakStmtNode*>(&stmt)) {
        throw BreakSignal();
    } else if (dynamic_cast<const ContinueStmtNode*>(&stmt)) {
        throw ContinueSignal();
    } else if (auto* node = dynamic_cast<const FunctionDeclStmtNode*>(&stmt)) {
        FunctionObj fn;
        fn.params = node->decl.params;
        fn.body = std::make_shared<BlockStmtNode>();
        static_cast<BlockStmtNode*>(fn.body.get())->block = *node->decl.body;
        fn.closure = currentEnv;
        currentEnv->define(node->decl.name, Value::makeFunction(std::move(fn)));
    }
}

Value Interpreter::evaluate(const Expr& expr) {
    if (auto* lit = dynamic_cast<const LiteralExpr*>(&expr)) return lit->value;
    if (auto* id = dynamic_cast<const IdentifierExpr*>(&expr)) return currentEnv->get(id->name);
    if (auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) return evaluateBinary(*bin);
    if (auto* un = dynamic_cast<const UnaryExpr*>(&expr)) return evaluateUnary(*un);
    if (auto* assign = dynamic_cast<const AssignExpr*>(&expr)) return evaluateAssign(*assign);
    if (auto* call = dynamic_cast<const CallExpr*>(&expr)) return evaluateCall(*call);
    if (auto* member = dynamic_cast<const MemberExpr*>(&expr)) return evaluateMember(*member);
    if (auto* arr = dynamic_cast<const ArrayExpr*>(&expr)) return evaluateArray(*arr);
    if (auto* obj = dynamic_cast<const ObjectExpr*>(&expr)) return evaluateObject(*obj);
    if (auto* fn = dynamic_cast<const FunctionExpr*>(&expr)) return evaluateFunction(*fn);
    if (auto* tern = dynamic_cast<const TernaryExpr*>(&expr)) return evaluateTernary(*tern);
    if (auto* nw = dynamic_cast<const NewExpr*>(&expr)) return evaluateNew(*nw);
    throw std::runtime_error("Unknown expression type");
}

Value Interpreter::evaluateBinary(const BinaryExpr& expr) {
    if (expr.op == BinOp::And) {
        Value left = evaluate(*expr.left);
        if (!left.isTruthy()) return left;
        return evaluate(*expr.right);
    }
    if (expr.op == BinOp::Or) {
        Value left = evaluate(*expr.left);
        if (left.isTruthy()) return left;
        return evaluate(*expr.right);
    }

    Value left = evaluate(*expr.left);
    Value right = evaluate(*expr.right);

    if (expr.op == BinOp::StrictEq) return Value::makeBool(left.strictEquals(right));
    if (expr.op == BinOp::StrictNotEq) return Value::makeBool(!left.strictEquals(right));
    if (expr.op == BinOp::Eq) return Value::makeBool(left.looseEquals(right));
    if (expr.op == BinOp::NotEq) return Value::makeBool(!left.looseEquals(right));

    if (expr.op == BinOp::Add) {
        if (left.type == ValueType::String || right.type == ValueType::String) {
            return Value::makeString(left.toString() + right.toString());
        }
        return Value::makeNumber(left.toNumber() + right.toNumber());
    }

    double a = left.toNumber();
    double b = right.toNumber();
    switch (expr.op) {
        case BinOp::Sub: return Value::makeNumber(a - b);
        case BinOp::Mul: return Value::makeNumber(a * b);
        case BinOp::Div: return Value::makeNumber(a / b);
        case BinOp::Mod: return Value::makeNumber(std::fmod(a, b));
        case BinOp::Pow: return Value::makeNumber(std::pow(a, b));
        case BinOp::Less: return Value::makeBool(a < b);
        case BinOp::LessEq: return Value::makeBool(a <= b);
        case BinOp::Greater: return Value::makeBool(a > b);
        case BinOp::GreaterEq: return Value::makeBool(a >= b);
        default: break;
    }
    return Value::makeUndefined();
}

Value Interpreter::evaluateUnary(const UnaryExpr& expr) {
    if (expr.op == UnOp::Not) return Value::makeBool(!evaluate(*expr.expr).isTruthy());
    if (expr.op == UnOp::Neg) return Value::makeNumber(-evaluate(*expr.expr).toNumber());
    if (expr.op == UnOp::Plus) return Value::makeNumber(+evaluate(*expr.expr).toNumber());

    if (expr.op == UnOp::PreInc || expr.op == UnOp::PreDec ||
        expr.op == UnOp::PostInc || expr.op == UnOp::PostDec) {
        double delta = (expr.op == UnOp::PreInc || expr.op == UnOp::PostInc) ? 1.0 : -1.0;
        bool isPre = (expr.op == UnOp::PreInc || expr.op == UnOp::PreDec);

        if (auto* id = dynamic_cast<const IdentifierExpr*>(expr.expr.get())) {
            Value& ref = currentEnv->get(id->name);
            double oldVal = ref.toNumber();
            ref = Value::makeNumber(oldVal + delta);
            return Value::makeNumber(isPre ? oldVal + delta : oldVal);
        }
        if (auto* member = dynamic_cast<const MemberExpr*>(expr.expr.get())) {
            Value obj = evaluate(*member->object);
            std::string key = member->computed
                                    ? evaluate(*member->computedKey).toString()
                                    : member->property;
            Value current = getProperty(obj, key);
            double oldVal = current.toNumber();
            Value updated = Value::makeNumber(oldVal + delta);
            setProperty(obj, key, updated);
            return Value::makeNumber(isPre ? oldVal + delta : oldVal);
        }
    }
    return Value::makeUndefined();
}

Value Interpreter::evaluateAssign(const AssignExpr& expr) {
    Value value = evaluate(*expr.value);
    Value computed;

    auto applyOp = [&](const Value& current) -> Value {
        if (expr.op == TokenType::Equal) return value;
        double cur = current.toNumber();
        double val = value.toNumber();
        switch (expr.op) {
            case TokenType::PlusEqual:
                if (current.type == ValueType::String || value.type == ValueType::String)
                    return Value::makeString(current.toString() + value.toString());
                return Value::makeNumber(cur + val);
            case TokenType::MinusEqual: return Value::makeNumber(cur - val);
            case TokenType::StarEqual: return Value::makeNumber(cur * val);
            case TokenType::SlashEqual: return Value::makeNumber(cur / val);
            case TokenType::PercentEqual: return Value::makeNumber(std::fmod(cur, val));
            default: return value;
        }
    };

    if (auto* id = dynamic_cast<const IdentifierExpr*>(expr.target.get())) {
        Value current = currentEnv->get(id->name);
        currentEnv->assign(id->name, applyOp(current));
        return currentEnv->get(id->name);
    }
    if (auto* member = dynamic_cast<const MemberExpr*>(expr.target.get())) {
        Value obj = evaluate(*member->object);
        std::string key = member->computed ? evaluate(*member->computedKey).toString() : member->property;
        Value current = getProperty(obj, key);
        Value result = applyOp(current);
        setProperty(obj, key, result);
        return result;
    }
    throw std::runtime_error("Invalid assignment target");
}

Value Interpreter::evaluateMember(const MemberExpr& expr) {
    Value obj = evaluate(*expr.object);
    std::string name = expr.computed ? evaluate(*expr.computedKey).toString() : expr.property;
    return getProperty(obj, name);
}

Value Interpreter::getProperty(const Value& obj, const std::string& name) {
    if (obj.type == ValueType::Object && obj.object) {
        auto it = obj.object->properties.find(name);
        if (it != obj.object->properties.end()) return it->second;
    }
    if (obj.type == ValueType::Array) {
        NativeFn method;
        if (lookupArrayMethod(name, method)) {
            return Value::makeNative(
                [method](Interpreter& i, const Value& self, const std::vector<Value>& args) {
                    return method(i, self, args);
                },
                name);
        }
        if (name == "length") return Value::makeNumber(static_cast<double>(obj.array->elements.size()));
        char* end = nullptr;
        long idx = std::strtol(name.c_str(), &end, 10);
        if (end && *end == '\0' && idx >= 0 &&
            static_cast<size_t>(idx) < obj.array->elements.size()) {
            return obj.array->elements[static_cast<size_t>(idx)];
        }
    }
    if (obj.type == ValueType::String) {
        NativeFn method;
        if (lookupStringMethod(name, method)) {
            return Value::makeNative(
                [method](Interpreter& i, const Value& self, const std::vector<Value>& args) {
                    return method(i, self, args);
                },
                name);
        }
        if (name == "length") return Value::makeNumber(static_cast<double>(obj.stringVal.size()));
        char* end = nullptr;
        long idx = std::strtol(name.c_str(), &end, 10);
        if (end && *end == '\0' && idx >= 0 &&
            static_cast<size_t>(idx) < obj.stringVal.size()) {
            return Value::makeString(std::string(1, obj.stringVal[static_cast<size_t>(idx)]));
        }
    }
    return Value::makeUndefined();
}

void Interpreter::setProperty(Value& obj, const std::string& name, const Value& value) {
    if (obj.type == ValueType::Object && obj.object) {
        obj.object->properties[name] = value;
        return;
    }
    if (obj.type == ValueType::Array) {
        char* end = nullptr;
        long idx = std::strtol(name.c_str(), &end, 10);
        if (end && *end == '\0' && idx >= 0) {
            size_t uidx = static_cast<size_t>(idx);
            if (uidx >= obj.array->elements.size()) obj.array->elements.resize(uidx + 1, Value::makeUndefined());
            obj.array->elements[uidx] = value;
            return;
        }
    }
    throw std::runtime_error("TypeError: Cannot set property '" + name + "'");
}

Value Interpreter::evaluateArray(const ArrayExpr& expr) {
    std::vector<Value> elements;
    for (size_t i = 0; i < expr.elements.size(); ++i) {
        if (i < expr.isSpread.size() && expr.isSpread[i]) {
            Value spreadVal = evaluate(*expr.elements[i]);
            if (spreadVal.type != ValueType::Array)
                throw std::runtime_error("TypeError: Spread requires array");
            elements.insert(elements.end(), spreadVal.array->elements.begin(),
                            spreadVal.array->elements.end());
        } else {
            elements.push_back(evaluate(*expr.elements[i]));
        }
    }
    return Value::makeArray(std::move(elements));
}

Value Interpreter::evaluateObject(const ObjectExpr& expr) {
    Value obj = Value::makeObject();
    for (const auto& prop : expr.properties) {
        std::string key = prop.computed ? evaluate(*prop.keyExpr).toString() : prop.key;
        obj.object->properties[key] = evaluate(*prop.value);
    }
    return obj;
}

Value Interpreter::evaluateFunction(const FunctionExpr& expr) {
    FunctionObj fn;
    fn.params = expr.params;
    fn.body = std::make_shared<BlockStmtNode>();
    static_cast<BlockStmtNode*>(fn.body.get())->block = *expr.body;
    fn.closure = currentEnv;
    fn.isArrow = expr.isArrow;
    return Value::makeFunction(std::move(fn));
}

Value Interpreter::evaluateTernary(const TernaryExpr& expr) {
    if (evaluate(*expr.condition).isTruthy()) return evaluate(*expr.thenExpr);
    return evaluate(*expr.elseExpr);
}

Value Interpreter::evaluateNew(const NewExpr& expr) {
    Value calleeVal = evaluate(*expr.callee);
    if (calleeVal.type == ValueType::NativeFunction && calleeVal.native->name == "Date") {
        std::vector<Value> args;
        for (const auto& arg : expr.args) args.push_back(evaluate(*arg));
        return createDateObject(args);
    }
    throw std::runtime_error("TypeError: Not a constructor");
}

Value Interpreter::evaluateCall(const CallExpr& expr) {
    Value callee = evaluate(*expr.callee);
    Value thisVal = Value::makeUndefined();

    if (auto* member = dynamic_cast<const MemberExpr*>(expr.callee.get())) {
        thisVal = evaluate(*member->object);
        callee = getProperty(thisVal, member->computed ? evaluate(*member->computedKey).toString()
                                                         : member->property);
    }

    std::vector<Value> args;
    for (const auto& arg : expr.args) args.push_back(evaluate(*arg));

    return callValue(callee, thisVal, args);
}

Value Interpreter::callValue(const Value& callee, const Value& thisVal, const std::vector<Value>& args) {
    if (callee.type == ValueType::NativeFunction) return invokeNative(*callee.native, thisVal, args);
    if (callee.type == ValueType::Function) return invokeFunction(*callee.function, thisVal, args);
    throw std::runtime_error("TypeError: " + callee.toString() + " is not a function");
}

Value Interpreter::invokeNative(const NativeFunctionObj& fn, const Value& thisVal,
                                const std::vector<Value>& args) {
    return fn.fn(*this, thisVal, args);
}

Value Interpreter::invokeFunction(const FunctionObj& fn, const Value& thisVal,
                                  const std::vector<Value>& args) {
    auto env = std::make_shared<Environment>(fn.closure);
    if (!fn.isArrow) env->define("this", thisVal);
    for (size_t i = 0; i < fn.params.size(); ++i) {
        Value arg = i < args.size() ? args[i] : Value::makeUndefined();
        env->define(fn.params[i], arg);
    }
    try {
        executeBlock(static_cast<const BlockStmtNode*>(fn.body.get())->block, env);
    } catch (const ReturnSignal& ret) {
        return ret.value;
    }
    return Value::makeUndefined();
}

bool Interpreter::lookupArrayMethod(const std::string& name, NativeFn& out) {
    static const std::unordered_map<std::string, NativeFn> methods = {
        {"push", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayPush(self, args); }},
        {"pop", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayPop(self, args); }},
        {"shift", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayShift(self, args); }},
        {"unshift", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayUnshift(self, args); }},
        {"slice", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arraySlice(self, args); }},
        {"splice", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arraySplice(i, self, args); }},
        {"concat", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayConcat(self, args); }},
        {"includes", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayIncludes(self, args); }},
        {"indexOf", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayIndexOf(self, args); }},
        {"reverse", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayReverse(self, args); }},
        {"sort", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arraySort(i, self, args); }},
        {"join", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return arrayJoin(self, args); }},
        {"map", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arrayMap(i, self, args); }},
        {"filter", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arrayFilter(i, self, args); }},
        {"reduce", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arrayReduce(i, self, args); }},
        {"find", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arrayFind(i, self, args); }},
        {"some", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arraySome(i, self, args); }},
        {"every", [](Interpreter& i, const Value& self, const std::vector<Value>& args) { return arrayEvery(i, self, args); }},
    };
    auto it = methods.find(name);
    if (it == methods.end()) return false;
    out = it->second;
    return true;
}

bool Interpreter::lookupStringMethod(const std::string& name, NativeFn& out) {
    static const std::unordered_map<std::string, NativeFn> methods = {
        {"replace", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringReplace(self, args); }},
        {"replaceAll", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringReplaceAll(self, args); }},
        {"substring", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringSubstring(self, args); }},
        {"slice", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringSlice(self, args); }},
        {"split", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringSplit(self, args); }},
        {"trim", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringTrim(self, args); }},
        {"toUpperCase", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringToUpperCase(self, args); }},
        {"toLowerCase", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringToLowerCase(self, args); }},
        {"includes", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringIncludes(self, args); }},
        {"startsWith", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringStartsWith(self, args); }},
        {"endsWith", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringEndsWith(self, args); }},
        {"indexOf", [](Interpreter&, const Value& self, const std::vector<Value>& args) { return stringIndexOf(self, args); }},
    };
    auto it = methods.find(name);
    if (it == methods.end()) return false;
    out = it->second;
    return true;
}

Value Interpreter::arrayPush(const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.push");
    for (const auto& arg : args) thisVal.array->elements.push_back(arg);
    return Value::makeNumber(static_cast<double>(thisVal.array->elements.size()));
}

Value Interpreter::arrayPop(const Value& thisVal, const std::vector<Value>&) {
    requireArray(thisVal, "Array.pop");
    if (thisVal.array->elements.empty()) return Value::makeUndefined();
    Value v = thisVal.array->elements.back();
    thisVal.array->elements.pop_back();
    return v;
}

Value Interpreter::arrayShift(const Value& thisVal, const std::vector<Value>&) {
    requireArray(thisVal, "Array.shift");
    if (thisVal.array->elements.empty()) return Value::makeUndefined();
    Value v = thisVal.array->elements.front();
    thisVal.array->elements.erase(thisVal.array->elements.begin());
    return v;
}

Value Interpreter::arrayUnshift(const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.unshift");
    thisVal.array->elements.insert(thisVal.array->elements.begin(), args.begin(), args.end());
    return Value::makeNumber(static_cast<double>(thisVal.array->elements.size()));
}

Value Interpreter::arraySlice(const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.slice");
    int len = static_cast<int>(thisVal.array->elements.size());
    int start = args.size() > 0 ? toInt32(args[0]) : 0;
    int end = args.size() > 1 ? toInt32(args[1]) : len;
    if (start < 0) start = std::max(0, len + start);
    if (end < 0) end = std::max(0, len + end);
    start = std::min(start, len);
    end = std::min(end, len);
    std::vector<Value> out;
    for (int i = start; i < end; ++i) out.push_back(thisVal.array->elements[static_cast<size_t>(i)]);
    return Value::makeArray(std::move(out));
}

Value Interpreter::arraySplice(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.splice");
    int len = static_cast<int>(thisVal.array->elements.size());
    int start = args.empty() ? 0 : toInt32(args[0]);
    int deleteCount = args.size() > 1 ? toInt32(args[1]) : len - start;
    if (start < 0) start = std::max(0, len + start);
    start = std::min(start, len);
    deleteCount = std::max(0, std::min(deleteCount, len - start));

    std::vector<Value> removed;
    for (int i = 0; i < deleteCount; ++i) {
        removed.push_back(thisVal.array->elements[static_cast<size_t>(start + i)]);
    }
    thisVal.array->elements.erase(thisVal.array->elements.begin() + start,
                                  thisVal.array->elements.begin() + start + deleteCount);
    if (args.size() > 2) {
        std::vector<Value> insertArgs(args.begin() + 2, args.end());
        thisVal.array->elements.insert(thisVal.array->elements.begin() + start, insertArgs.begin(),
                                       insertArgs.end());
    }
    return Value::makeArray(std::move(removed));
}

Value Interpreter::arrayConcat(const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.concat");
    std::vector<Value> out = thisVal.array->elements;
    for (const auto& arg : args) {
        if (arg.type == ValueType::Array) {
            out.insert(out.end(), arg.array->elements.begin(), arg.array->elements.end());
        } else {
            out.push_back(arg);
        }
    }
    return Value::makeArray(std::move(out));
}

Value Interpreter::arrayIncludes(const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.includes");
    Value search = args.empty() ? Value::makeUndefined() : args[0];
    for (const auto& el : thisVal.array->elements) {
        if (el.strictEquals(search)) return Value::makeBool(true);
    }
    return Value::makeBool(false);
}

Value Interpreter::arrayIndexOf(const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.indexOf");
    Value search = args.empty() ? Value::makeUndefined() : args[0];
    for (size_t i = 0; i < thisVal.array->elements.size(); ++i) {
        if (thisVal.array->elements[i].strictEquals(search))
            return Value::makeNumber(static_cast<double>(i));
    }
    return Value::makeNumber(-1);
}

Value Interpreter::arrayReverse(const Value& thisVal, const std::vector<Value>&) {
    requireArray(thisVal, "Array.reverse");
    std::reverse(thisVal.array->elements.begin(), thisVal.array->elements.end());
    return thisVal;
}

Value Interpreter::arrayJoin(const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.join");
    std::string sep = args.empty() ? "," : args[0].toString();
    std::string result;
    for (size_t i = 0; i < thisVal.array->elements.size(); ++i) {
        if (i > 0) result += sep;
        result += thisVal.array->elements[i].toString();
    }
    return Value::makeString(result);
}

Value Interpreter::arraySort(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.sort");
    auto& elems = thisVal.array->elements;
    if (args.empty()) {
        std::sort(elems.begin(), elems.end(), [](const Value& a, const Value& b) {
            return a.toString() < b.toString();
        });
    } else {
        Value compareFn = args[0];
        std::sort(elems.begin(), elems.end(), [&](const Value& a, const Value& b) {
            Value result = interp.callValue(compareFn, Value::makeUndefined(), {a, b});
            return result.toNumber() < 0;
        });
    }
    return thisVal;
}

Value Interpreter::arrayMap(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.map");
    if (args.empty() || args[0].type != ValueType::Function && args[0].type != ValueType::NativeFunction)
        throw std::runtime_error("TypeError: map requires function");
    std::vector<Value> out;
    for (size_t i = 0; i < thisVal.array->elements.size(); ++i) {
        out.push_back(interp.callValue(args[0], Value::makeUndefined(),
                                       {thisVal.array->elements[i], Value::makeNumber(static_cast<double>(i)),
                                        thisVal}));
    }
    return Value::makeArray(std::move(out));
}

Value Interpreter::arrayFilter(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.filter");
    std::vector<Value> out;
    for (size_t i = 0; i < thisVal.array->elements.size(); ++i) {
        Value keep = interp.callValue(args[0], Value::makeUndefined(),
                                      {thisVal.array->elements[i], Value::makeNumber(static_cast<double>(i)),
                                       thisVal});
        if (keep.isTruthy()) out.push_back(thisVal.array->elements[i]);
    }
    return Value::makeArray(std::move(out));
}

Value Interpreter::arrayReduce(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.reduce");
    size_t start = 0;
    Value accumulator;
    if (args.size() > 1) {
        accumulator = args[1];
    } else {
        if (thisVal.array->elements.empty()) throw std::runtime_error("TypeError: Reduce of empty array");
        accumulator = thisVal.array->elements[0];
        start = 1;
    }
    for (size_t i = start; i < thisVal.array->elements.size(); ++i) {
        accumulator = interp.callValue(args[0], Value::makeUndefined(),
                                         {accumulator, thisVal.array->elements[i],
                                          Value::makeNumber(static_cast<double>(i)), thisVal});
    }
    return accumulator;
}

Value Interpreter::arrayFind(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.find");
    for (size_t i = 0; i < thisVal.array->elements.size(); ++i) {
        Value ok = interp.callValue(args[0], Value::makeUndefined(),
                                    {thisVal.array->elements[i], Value::makeNumber(static_cast<double>(i)),
                                     thisVal});
        if (ok.isTruthy()) return thisVal.array->elements[i];
    }
    return Value::makeUndefined();
}

Value Interpreter::arraySome(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.some");
    for (size_t i = 0; i < thisVal.array->elements.size(); ++i) {
        Value ok = interp.callValue(args[0], Value::makeUndefined(),
                                    {thisVal.array->elements[i], Value::makeNumber(static_cast<double>(i)),
                                     thisVal});
        if (ok.isTruthy()) return Value::makeBool(true);
    }
    return Value::makeBool(false);
}

Value Interpreter::arrayEvery(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args) {
    requireArray(thisVal, "Array.every");
    for (size_t i = 0; i < thisVal.array->elements.size(); ++i) {
        Value ok = interp.callValue(args[0], Value::makeUndefined(),
                                    {thisVal.array->elements[i], Value::makeNumber(static_cast<double>(i)),
                                     thisVal});
        if (!ok.isTruthy()) return Value::makeBool(false);
    }
    return Value::makeBool(true);
}

Value Interpreter::stringReplace(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.replace");
    std::string search = args.size() > 0 ? args[0].toString() : "";
    std::string repl = args.size() > 1 ? args[1].toString() : "";
    std::string s = thisVal.stringVal;
    size_t pos = s.find(search);
    if (pos == std::string::npos) return thisVal;
    s.replace(pos, search.size(), repl);
    return Value::makeString(s);
}

Value Interpreter::stringReplaceAll(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.replaceAll");
    std::string search = args.size() > 0 ? args[0].toString() : "";
    std::string repl = args.size() > 1 ? args[1].toString() : "";
    std::string s = thisVal.stringVal;
    if (search.empty()) return thisVal;
    size_t pos = 0;
    while ((pos = s.find(search, pos)) != std::string::npos) {
        s.replace(pos, search.size(), repl);
        pos += repl.size();
    }
    return Value::makeString(s);
}

Value Interpreter::stringSubstring(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.substring");
    int len = static_cast<int>(thisVal.stringVal.size());
    int start = args.size() > 0 ? toInt32(args[0]) : 0;
    int end = args.size() > 1 ? toInt32(args[1]) : len;
    start = std::max(0, std::min(start, len));
    end = std::max(0, std::min(end, len));
    if (start > end) std::swap(start, end);
    return Value::makeString(thisVal.stringVal.substr(static_cast<size_t>(start),
                                                        static_cast<size_t>(end - start)));
}

Value Interpreter::stringSlice(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.slice");
    int len = static_cast<int>(thisVal.stringVal.size());
    int start = args.size() > 0 ? toInt32(args[0]) : 0;
    int end = args.size() > 1 ? toInt32(args[1]) : len;
    if (start < 0) start = std::max(0, len + start);
    if (end < 0) end = std::max(0, len + end);
    start = std::min(start, len);
    end = std::min(end, len);
    if (start >= end) return Value::makeString("");
    return Value::makeString(thisVal.stringVal.substr(static_cast<size_t>(start),
                                                        static_cast<size_t>(end - start)));
}

Value Interpreter::stringSplit(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.split");
    std::string sep = args.size() > 0 ? args[0].toString() : " ";
    std::vector<Value> parts;
    if (sep.empty()) {
        for (char c : thisVal.stringVal) parts.push_back(Value::makeString(std::string(1, c)));
        return Value::makeArray(std::move(parts));
    }
    std::string s = thisVal.stringVal;
    size_t pos = 0;
    while (true) {
        size_t found = s.find(sep, pos);
        if (found == std::string::npos) {
            parts.push_back(Value::makeString(s.substr(pos)));
            break;
        }
        parts.push_back(Value::makeString(s.substr(pos, found - pos)));
        pos = found + sep.size();
    }
    return Value::makeArray(std::move(parts));
}

Value Interpreter::stringTrim(const Value& thisVal, const std::vector<Value>&) {
    requireString(thisVal, "String.trim");
    std::string s = thisVal.stringVal;
    size_t start = s.find_first_not_of(" \t\n\r\f\v");
    if (start == std::string::npos) return Value::makeString("");
    size_t end = s.find_last_not_of(" \t\n\r\f\v");
    return Value::makeString(s.substr(start, end - start + 1));
}

Value Interpreter::stringToUpperCase(const Value& thisVal, const std::vector<Value>&) {
    requireString(thisVal, "String.toUpperCase");
    std::string s = thisVal.stringVal;
    std::transform(s.begin(), s.end(), s.begin(), ::toupper);
    return Value::makeString(s);
}

Value Interpreter::stringToLowerCase(const Value& thisVal, const std::vector<Value>&) {
    requireString(thisVal, "String.toLowerCase");
    std::string s = thisVal.stringVal;
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return Value::makeString(s);
}

Value Interpreter::stringIncludes(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.includes");
    std::string search = args.size() > 0 ? args[0].toString() : "";
    return Value::makeBool(thisVal.stringVal.find(search) != std::string::npos);
}

Value Interpreter::stringStartsWith(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.startsWith");
    std::string search = args.size() > 0 ? args[0].toString() : "";
    return Value::makeBool(thisVal.stringVal.rfind(search, 0) == 0);
}

Value Interpreter::stringEndsWith(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.endsWith");
    std::string search = args.size() > 0 ? args[0].toString() : "";
    if (search.size() > thisVal.stringVal.size()) return Value::makeBool(false);
    return Value::makeBool(thisVal.stringVal.compare(thisVal.stringVal.size() - search.size(),
                                                     search.size(), search) == 0);
}

Value Interpreter::stringIndexOf(const Value& thisVal, const std::vector<Value>& args) {
    requireString(thisVal, "String.indexOf");
    std::string search = args.size() > 0 ? args[0].toString() : "";
    size_t pos = thisVal.stringVal.find(search);
    return Value::makeNumber(pos == std::string::npos ? -1 : static_cast<double>(pos));
}

Value Interpreter::createDateObject(const std::vector<Value>& args) {
    Value date = Value::makeObject();
    double ms = 0;
    if (args.empty()) {
        ms = static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::system_clock::now().time_since_epoch())
                                     .count());
    } else if (args.size() == 1 && args[0].type == ValueType::String) {
        ms = static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::system_clock::now().time_since_epoch())
                                     .count());
    } else {
        ms = args[0].toNumber();
    }
    date.object->properties["__time"] = Value::makeNumber(ms);
    date.object->properties["getTime"] = Value::makeNative(
        [](Interpreter&, const Value& self, const std::vector<Value>&) { return dateGetTime(self, {}); },
        "getTime");
    date.object->properties["toString"] = Value::makeNative(
        [](Interpreter&, const Value& self, const std::vector<Value>&) { return dateToString(self, {}); },
        "toString");
    return date;
}

Value Interpreter::dateGetTime(const Value& thisVal, const std::vector<Value>&) {
    if (thisVal.type != ValueType::Object) return Value::makeNumber(0);
    auto it = thisVal.object->properties.find("__time");
    if (it == thisVal.object->properties.end()) return Value::makeNumber(0);
    return it->second;
}

Value Interpreter::dateToString(const Value& thisVal, const std::vector<Value>&) {
    double ms = dateGetTime(thisVal, {}).toNumber();
    return Value::makeString(std::to_string(static_cast<long long>(ms)));
}

double Interpreter::toInteger(const Value& v) {
    double n = v.toNumber();
    if (std::isnan(n)) return 0;
    if (n == 0.0 || std::isinf(n)) return n;
    return n >= 0 ? std::floor(n) : std::ceil(n);
}

int Interpreter::toInt32(const Value& v) {
    return static_cast<int>(toInteger(v));
}

std::string Interpreter::toStringValue(const Value& v) { return v.toString(); }

}  // namespace js

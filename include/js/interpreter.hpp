#pragma once

#include "js/ast.hpp"
#include "js/value.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace js {

struct ReturnSignal {
    Value value;
    explicit ReturnSignal(Value v) : value(std::move(v)) {}
};

struct BreakSignal {};
struct ContinueSignal {};

class Interpreter {
public:
    Interpreter();

    void execute(const Program& program);

    Value evaluate(const Expr& expr);
    void executeStmt(const Stmt& stmt);
    void executeBlock(const BlockStmt& block, std::shared_ptr<Environment> env);

    Value callValue(const Value& callee, const Value& thisVal, const std::vector<Value>& args);

    static Value getProperty(const Value& obj, const std::string& name);
    static void setProperty(Value& obj, const std::string& name, const Value& value);

    std::shared_ptr<Environment> globalEnv;
    std::shared_ptr<Environment> currentEnv;

private:
    void setupGlobals();
    Value evaluateBinary(const BinaryExpr& expr);
    Value evaluateUnary(const UnaryExpr& expr);
    Value evaluateAssign(const AssignExpr& expr);
    Value evaluateCall(const CallExpr& expr);
    Value evaluateMember(const MemberExpr& expr);
    Value evaluateArray(const ArrayExpr& expr);
    Value evaluateObject(const ObjectExpr& expr);
    Value evaluateFunction(const FunctionExpr& expr);
    Value evaluateTernary(const TernaryExpr& expr);
    Value evaluateNew(const NewExpr& expr);

    Value invokeFunction(const FunctionObj& fn, const Value& thisVal, const std::vector<Value>& args);
    Value invokeNative(const NativeFunctionObj& fn, const Value& thisVal, const std::vector<Value>& args);

    static Value arrayPush(const Value& thisVal, const std::vector<Value>& args);
    static Value arrayPop(const Value& thisVal, const std::vector<Value>& args);
    static Value arrayShift(const Value& thisVal, const std::vector<Value>& args);
    static Value arrayUnshift(const Value& thisVal, const std::vector<Value>& args);
    static Value arraySlice(const Value& thisVal, const std::vector<Value>& args);
    static Value arraySplice(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arrayConcat(const Value& thisVal, const std::vector<Value>& args);
    static Value arrayIncludes(const Value& thisVal, const std::vector<Value>& args);
    static Value arrayIndexOf(const Value& thisVal, const std::vector<Value>& args);
    static Value arrayReverse(const Value& thisVal, const std::vector<Value>& args);
    static Value arraySort(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arrayMap(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arrayFilter(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arrayReduce(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arrayFind(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arraySome(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arrayEvery(Interpreter& interp, const Value& thisVal, const std::vector<Value>& args);
    static Value arrayJoin(const Value& thisVal, const std::vector<Value>& args);

    static Value stringReplace(const Value& thisVal, const std::vector<Value>& args);
    static Value stringReplaceAll(const Value& thisVal, const std::vector<Value>& args);
    static Value stringSubstring(const Value& thisVal, const std::vector<Value>& args);
    static Value stringSlice(const Value& thisVal, const std::vector<Value>& args);
    static Value stringSplit(const Value& thisVal, const std::vector<Value>& args);
    static Value stringTrim(const Value& thisVal, const std::vector<Value>& args);
    static Value stringToUpperCase(const Value& thisVal, const std::vector<Value>& args);
    static Value stringToLowerCase(const Value& thisVal, const std::vector<Value>& args);
    static Value stringIncludes(const Value& thisVal, const std::vector<Value>& args);
    static Value stringStartsWith(const Value& thisVal, const std::vector<Value>& args);
    static Value stringEndsWith(const Value& thisVal, const std::vector<Value>& args);
    static Value stringIndexOf(const Value& thisVal, const std::vector<Value>& args);

    static bool lookupArrayMethod(const std::string& name, NativeFn& out);
    static bool lookupStringMethod(const std::string& name, NativeFn& out);

    static Value createDateObject(const std::vector<Value>& args);
    static Value dateGetTime(const Value& thisVal, const std::vector<Value>& args);
    static Value dateToString(const Value& thisVal, const std::vector<Value>& args);

    static double toInteger(const Value& v);
    static int toInt32(const Value& v);
    static std::string toStringValue(const Value& v);
};

}  // namespace js

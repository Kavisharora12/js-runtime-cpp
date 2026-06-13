#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace js {

class Interpreter;
class Environment;
class Stmt;

enum class ValueType {
    Null,
    Undefined,
    Bool,
    Number,
    String,
    Object,
    Array,
    Function,
    NativeFunction
};

struct ObjectObj;
struct ArrayObj;
struct FunctionObj;
struct NativeFunctionObj;

class Value {
public:
    ValueType type = ValueType::Undefined;
    bool boolVal = false;
    double numberVal = 0.0;
    std::string stringVal;
    std::shared_ptr<ObjectObj> object;
    std::shared_ptr<ArrayObj> array;
    std::shared_ptr<FunctionObj> function;
    std::shared_ptr<NativeFunctionObj> native;

    Value();
    static Value makeNull();
    static Value makeUndefined();
    static Value makeBool(bool v);
    static Value makeNumber(double v);
    static Value makeString(std::string v);
    static Value makeObject();
    static Value makeArray();
    static Value makeArray(std::vector<Value> elems);
    static Value makeFunction(FunctionObj fn);
    static Value makeNative(std::function<Value(Interpreter&, const Value&, const std::vector<Value>&)> fn,
                            std::string name = "");

    bool isTruthy() const;
    std::string toString() const;
    double toNumber() const;
    bool strictEquals(const Value& other) const;
    bool looseEquals(const Value& other) const;
};

struct ObjectObj {
    std::unordered_map<std::string, Value> properties;
};

struct ArrayObj {
    std::vector<Value> elements;
};

struct FunctionObj {
    std::vector<std::string> params;
    std::shared_ptr<Stmt> body;
    std::shared_ptr<Environment> closure;
    bool isArrow = false;
};

using NativeFn = std::function<Value(Interpreter& interp, const Value& thisVal,
                                      const std::vector<Value>& args)>;

struct NativeFunctionObj {
    NativeFn fn;
    std::string name;
};

class Environment : public std::enable_shared_from_this<Environment> {
public:
    std::unordered_map<std::string, Value> vars;
    std::shared_ptr<Environment> parent;
    bool isConst(const std::string& name) const;
    std::unordered_map<std::string, bool> constNames;

    explicit Environment(std::shared_ptr<Environment> parentEnv = nullptr);

    void define(const std::string& name, const Value& value, bool isConstVar = false);
    Value& get(const std::string& name);
    void assign(const std::string& name, const Value& value);
};

}  // namespace js

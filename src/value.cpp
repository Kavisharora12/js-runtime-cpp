#include "js/value.hpp"

#include <cmath>
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace js {

Value::Value() = default;

Value Value::makeNull() {
    Value v;
    v.type = ValueType::Null;
    return v;
}

Value Value::makeUndefined() {
    Value v;
    v.type = ValueType::Undefined;
    return v;
}

Value Value::makeBool(bool v) {
    Value val;
    val.type = ValueType::Bool;
    val.boolVal = v;
    return val;
}

Value Value::makeNumber(double v) {
    Value val;
    val.type = ValueType::Number;
    val.numberVal = v;
    return val;
}

Value Value::makeString(std::string v) {
    Value val;
    val.type = ValueType::String;
    val.stringVal = std::move(v);
    return val;
}

Value Value::makeObject() {
    Value val;
    val.type = ValueType::Object;
    val.object = std::make_shared<ObjectObj>();
    return val;
}

Value Value::makeArray() {
    Value val;
    val.type = ValueType::Array;
    val.array = std::make_shared<ArrayObj>();
    return val;
}

Value Value::makeArray(std::vector<Value> elems) {
    Value val = makeArray();
    val.array->elements = std::move(elems);
    return val;
}

Value Value::makeFunction(FunctionObj fn) {
    Value val;
    val.type = ValueType::Function;
    val.function = std::make_shared<FunctionObj>(std::move(fn));
    return val;
}

Value Value::makeNative(std::function<Value(Interpreter&, const Value&, const std::vector<Value>&)> fn,
                        std::string name) {
    Value val;
    val.type = ValueType::NativeFunction;
    val.native = std::make_shared<NativeFunctionObj>();
    val.native->fn = std::move(fn);
    val.native->name = std::move(name);
    return val;
}

bool Value::isTruthy() const {
    switch (type) {
        case ValueType::Null:
        case ValueType::Undefined:
            return false;
        case ValueType::Bool:
            return boolVal;
        case ValueType::Number:
            return numberVal != 0.0 && !std::isnan(numberVal);
        case ValueType::String:
            return !stringVal.empty();
        default:
            return true;
    }
}

std::string Value::toString() const {
    switch (type) {
        case ValueType::Null:
            return "null";
        case ValueType::Undefined:
            return "undefined";
        case ValueType::Bool:
            return boolVal ? "true" : "false";
        case ValueType::Number: {
            if (std::isnan(numberVal)) return "NaN";
            if (numberVal == std::floor(numberVal) && std::abs(numberVal) < 1e15) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(numberVal));
                return buf;
            }
            char buf[64];
            snprintf(buf, sizeof(buf), "%.14g", numberVal);
            return buf;
        }
        case ValueType::String:
            return stringVal;
        case ValueType::Function:
            return "[Function]";
        case ValueType::NativeFunction:
            return "[Function: " + native->name + "]";
        case ValueType::Array:
            return "[Array]";
        case ValueType::Object:
            return "[Object]";
    }
    return "";
}

double Value::toNumber() const {
    switch (type) {
        case ValueType::Null:
            return 0.0;
        case ValueType::Undefined:
            return std::nan("");
        case ValueType::Bool:
            return boolVal ? 1.0 : 0.0;
        case ValueType::Number:
            return numberVal;
        case ValueType::String: {
            if (stringVal.empty()) return 0.0;
            try {
                return std::stod(stringVal);
            } catch (...) {
                return std::nan("");
            }
        }
        default:
            return std::nan("");
    }
}

bool Value::strictEquals(const Value& other) const {
    if (type != other.type) return false;
    switch (type) {
        case ValueType::Null:
        case ValueType::Undefined:
            return true;
        case ValueType::Bool:
            return boolVal == other.boolVal;
        case ValueType::Number:
            if (std::isnan(numberVal) || std::isnan(other.numberVal)) return false;
            return numberVal == other.numberVal;
        case ValueType::String:
            return stringVal == other.stringVal;
        case ValueType::Function:
        case ValueType::NativeFunction:
        case ValueType::Array:
        case ValueType::Object:
            return this == &other;
        default:
            return false;
    }
}

bool Value::looseEquals(const Value& other) const {
    if (strictEquals(other)) return true;
    if (type == ValueType::Null && other.type == ValueType::Undefined) return true;
    if (type == ValueType::Undefined && other.type == ValueType::Null) return true;
    if (type == ValueType::Number && other.type == ValueType::String) {
        return numberVal == other.toNumber();
    }
    if (type == ValueType::String && other.type == ValueType::Number) {
        return toNumber() == other.numberVal;
    }
    if (type == ValueType::Bool) {
        return makeNumber(toNumber()).looseEquals(other);
    }
    if (other.type == ValueType::Bool) {
        return looseEquals(makeNumber(other.toNumber()));
    }
    return false;
}

Environment::Environment(std::shared_ptr<Environment> parentEnv)
    : parent(std::move(parentEnv)) {}

bool Environment::isConst(const std::string& name) const {
    auto it = constNames.find(name);
    if (it != constNames.end()) return it->second;
    if (parent) return parent->isConst(name);
    return false;
}

void Environment::define(const std::string& name, const Value& value, bool isConstVar) {
    vars[name] = value;
    if (isConstVar) constNames[name] = true;
}

Value& Environment::get(const std::string& name) {
    auto it = vars.find(name);
    if (it != vars.end()) return it->second;
    if (parent) return parent->get(name);
    throw std::runtime_error("ReferenceError: " + name + " is not defined");
}

void Environment::assign(const std::string& name, const Value& value) {
    auto it = vars.find(name);
    if (it != vars.end()) {
        if (isConst(name)) {
            throw std::runtime_error("TypeError: Assignment to constant variable.");
        }
        it->second = value;
        return;
    }
    if (parent) {
        parent->assign(name, value);
        return;
    }
    throw std::runtime_error("ReferenceError: " + name + " is not defined");
}

}  // namespace js

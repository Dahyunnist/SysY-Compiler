#ifndef IR_IR_HPP
#define IR_IR_HPP

#include <iostream>
#include <list>
#include <memory>
#include <string>

#include "common.hpp"

namespace IR {

class Node {
  public:
    virtual std::string to_string() const = 0;
    virtual ~Node() = default; // make the class polymorphic
};
using NodePtr = std::shared_ptr<Node>;

#define IRDefine(x)                                                            \
    class x;                                                                   \
    using x##Ptr = std::shared_ptr<x>;

#include "ir.def"

enum class IdType {
    GLOBAL,
    LOCAL,
    PARAM,
};

class Id : public Node {
  public:
    std::string name;
    IdType id_type;

    Id(std::string name, IdType id_type) : name(name), id_type(id_type) {}
    static IdPtr create(std::string name, IdType id_type) {
        return std::make_shared<Id>(name, id_type);
    }

    std::string to_string() const override {
        switch (id_type) {
        case IdType::GLOBAL:
            return "@" + name;
        case IdType::LOCAL:
            return "%" + name;
        case IdType::PARAM:
            return "#" + name;
        }
    }
};

enum class ConstType { INT, None, Unit };

class Const : public Node {
  public:
    ConstType const_type;
    int value;

    Const(int value) : const_type(ConstType::INT), value(value) {}
    Const(ConstType const_type) : const_type(const_type) {}
    static ConstPtr create(int value) { return std::make_shared<Const>(value); }

    static ConstPtr unit_const;
    static ConstPtr none_const;

    std::string to_string() const override { return std::to_string(value); }
};

inline ConstPtr Const::unit_const = std::make_shared<Const>(ConstType::Unit);
inline ConstPtr Const::none_const = std::make_shared<Const>(ConstType::None);

enum class ValueType { Id, Const };

class Value : public Node {
  public:
    ValueType value_type;
    NodePtr value; // Id or Const

    static const ValuePtr none_value;
    static const ValuePtr unit_value;

    Value(NodePtr value) : value(value) {
        if (std::dynamic_pointer_cast<Id>(value)) {
            value_type = ValueType::Id;
        } else {
            value_type = ValueType::Const;
        }
    }

    Value(int value) : value(Const::create(value)) {
        value_type = ValueType::Const;
    }

    Value(std::string name) : value(Id::create(name, IdType::LOCAL)) {
        value_type = ValueType::Id;
    }

    Value(IdPtr id) : value(id) { value_type = ValueType::Id; }

    Value(ConstPtr constant) : value(constant) {
        value_type = ValueType::Const;
    }

    static ValuePtr create(int value) { return std::make_shared<Value>(value); }
    static ValuePtr create(std::string name) {
        return std::make_shared<Value>(name);
    }
    static ValuePtr create(IdPtr id) { return std::make_shared<Value>(id); }
    static ValuePtr create(ConstPtr constant) {
        return std::make_shared<Value>(constant);
    }

    std::string to_string() const override { return value->to_string(); }
};

inline const ValuePtr Value::none_value = Value::create(Const::none_const);
inline const ValuePtr Value::unit_value = Value::create(Const::unit_const);

inline std::string op2string(BinaryOp op) {
    switch (op) {
    case BinaryOp::Add:
        return "add";
    case BinaryOp::Sub:
        return "sub";
    }
}

class BinExpr : public Node {
  public:
    IdPtr recv;
    BinaryOp op;
    ValuePtr lhs, rhs;

    BinExpr(IdPtr recv, BinaryOp op, ValuePtr lhs, ValuePtr rhs)
        : recv(recv), op(op), lhs(lhs), rhs(rhs) {}

    static BinExprPtr create(IdPtr recv, BinaryOp op, ValuePtr lhs,
                             ValuePtr rhs) {
        return std::make_shared<BinExpr>(recv, op, lhs, rhs);
    }

    std::string to_string() const override {
        return "let " + recv->to_string() + " = " + op2string(op) + " " +
               lhs->to_string() + ", " + rhs->to_string();
    }
};

class Call : public Node {
  public:
    IdPtr recv;
    IdPtr func;
    std::vector<ValuePtr> args;

    Call(IdPtr recv, IdPtr func, std::vector<ValuePtr> args)
        : recv(recv), func(func), args(args) {}

    static CallPtr create(IdPtr recv, IdPtr func, std::vector<ValuePtr> args) {
        return std::make_shared<Call>(recv, func, args);
    }

    std::string to_string() const override {
        std::string call_str =
            "let " + recv->to_string() + " = call " + func->to_string();
        for (const auto &arg : args) {
            call_str += ", ";
            call_str += arg->to_string();
        }
        return call_str;
    }
};

class Alloc : public Node {
  public:
    IdPtr recv;
    BasicType type;
    int size;

    Alloc(IdPtr recv, BasicType type, int size)
        : recv(recv), type((type)), size(size) {}

    static AllocPtr create(IdPtr recv, BasicType type, int size) {
        return std::make_shared<Alloc>(recv, type, size);
    }

    std::string to_string() const override {
        return "let " + recv->to_string() + " = alloc " + type_to_string(type) +
               ", " + std::to_string(size);
    }
};

class Load : public Node {
  public:
    IdPtr recv;
    IdPtr id;

    Load(IdPtr recv, IdPtr id) : recv(recv), id(id) {}
    static LoadPtr create(IdPtr recv, IdPtr id) {
        return std::make_shared<Load>(recv, id);
    }

    std::string to_string() const override {
        return "let " + recv->to_string() + " = load " + id->to_string();
    }
};

class Store : public Node {
  public:
    IdPtr recv;
    ValuePtr value;
    IdPtr id;

    Store(IdPtr recv, ValuePtr value, IdPtr id)
        : recv(recv), value(value), id(id) {}

    static StorePtr create(IdPtr recv, ValuePtr value, IdPtr id) {
        return std::make_shared<Store>(recv, value, id);
    }

    std::string to_string() const override {
        return "let " + recv->to_string() + " = store " + value->to_string() +
               ", " + id->to_string();
    }
};

class Return : public Node {
  public:
    ValuePtr value;

    Return(ValuePtr value) : value(value) {}
    Return() : value(Value::unit_value) {}
    static ReturnPtr create(ValuePtr value) {
        return std::make_shared<Return>(value);
    }
    static ReturnPtr create() { return std::make_shared<Return>(); }

    std::string to_string() const override {
        return "ret " + value->to_string();
    }
};

class Jmp : public Node {
  public:
    IdPtr label;

    Jmp(IdPtr label) : label(label) {}
    static JmpPtr create(IdPtr label) { return std::make_shared<Jmp>(label); }

    std::string to_string() const override {
        return "jmp " + label->to_string();
    }
};

class BasicBlock : public Node {
  public:
    IdPtr label;
    std::list<NodePtr> insts; // Binding or Terminator
    std::vector<BasicBlockPtr> successors;
    std::vector<BasicBlockPtr> predecessors;

    BasicBlock(IdPtr label) : label(label) {}
    static BasicBlockPtr create(IdPtr label) {
        return std::make_shared<BasicBlock>(label);
    }

    std::string to_string() const override {
        std::string block_str = label->to_string() + ":\n";
        for (auto &inst : insts) {
            block_str += "  " + inst->to_string() + "\n";
        }
        return block_str;
    }
};

class Body : public Node {
  public:
    std::vector<BasicBlockPtr> bbs;

    Body(std::vector<BasicBlockPtr> bbs) : bbs(bbs) {}

    Body() = default;
    static BodyPtr create() { return std::make_shared<Body>(); }

    std::string to_string() const override {
        std::string body_str;
        for (const auto &bb : bbs) {
            body_str += bb->to_string();
        }
        return body_str;
    }
};

class Function : public Node {
  public:
    IdPtr id;
    BasicType return_type;
    std::list<NodePtr> allocs;
    std::vector<IdPtr> temps;
    BodyPtr body;

    Function(IdPtr id, BasicType return_type)
        : id(id), return_type(return_type), body(Body::create()) {}
    static FunctionPtr create(IdPtr id, BasicType return_type) {
        return std::make_shared<Function>(id, return_type);
    }

    std::string to_string() const override {
        std::string func_str = "fn " + id->to_string() + "() -> ";
        func_str += type_to_string(return_type);
        func_str += "{\n";
        func_str += body->to_string();
        func_str += "}\n";
        return func_str;
    }
};

class Module : public Node {
  public:
    std::vector<FunctionPtr> functions;

    Module(std::vector<FunctionPtr> functions) : functions(functions) {}
    Module() = default;
    static ModulePtr create() { return std::make_shared<Module>(); }

    std::string to_string() const override {
        std::string module_str;
        for (const auto &func : functions) {
            module_str += func->to_string();
        }
        return module_str;
    }
};

inline std::ostream &operator<<(std::ostream &os, const IR::ModulePtr module) {
    os << module->to_string();
    return os;
}

} // namespace IR
#endif // IR_IR_HPP
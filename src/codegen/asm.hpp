#ifndef CODEGEN_ASM_HPP
#define CODEGEN_ASM_HPP

#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "common.hpp"
#include "ir/ir.hpp"

namespace ASM {

class Reg {
 public:
  static const Reg zero, ra, sp, gp, tp, t0, t1, t2, fp, s1, a0, a1, a2, a3, a4, a5, a6, a7, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, t3, t4, t5, t6;


  std::string name;

  Reg(std::string name) : name(name), physical(false){
    static const std::set<std::string> physical_registers = {
        "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "fp", "s1", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};
    if(physical_registers.find(name) != physical_registers.end()){
      physical = true;
    }
  }

  Reg(IR::IdPtr id) : name(id->name), physical(false){}

  bool operator==(const Reg& other) const {
    return name == other.name && physical == other.physical;
  }
  bool operator!=(const Reg& other) const { return !(*this == other); }
  bool operator<(const Reg& other) const { return name < other.name; }
  bool is_phys() const { return physical; }

 private:
  bool physical;
  Reg(std::string name, bool physical) : name(name), physical(physical){}
};

inline const Reg Reg::zero("zero", true), Reg::ra("ra", true), Reg::sp("sp", true), Reg::gp("gp", true), Reg::tp("tp", true), Reg::t0("t0", true), Reg::t1("t1", true), Reg::t2("t2", true), Reg::fp("fp", true), Reg::s1("s1", true), Reg::a0("a0", true), Reg::a1("a1", true), Reg::a2("a2", true), Reg::a3("a3", true), Reg::a4("a4", true), Reg::a5("a5", true), Reg::a6("a6", true), Reg::a7("a7", true), Reg::s2("s2", true), Reg::s3("s3", true), Reg::s4("s4", true), Reg::s5("s5", true), Reg::s6("s6", true), Reg::s7("s7", true), Reg::s8("s8", true), Reg::s9("s9", true), Reg::s10("s10", true), Reg::s11("s11", true), Reg::t3("t3", true), Reg::t4("t4", true), Reg::t5("t5", true), Reg::t6("t6", true);


using RegMap = std::map<Reg, Reg>;

class Inst {
 public:
  virtual std::string to_string() const = 0;
  virtual ~Inst() = default;  // make the class polymorphic

  /// @brief 获取指令使用的寄存器
  /// @return 使用的寄存器集合
  virtual std::set<Reg> get_uses() const = 0;

  /// @brief 获取指令定义的寄存器
  /// @return 定义的寄存器集合
  virtual std::set<Reg> get_defs() const = 0;

  /// @brief 替换指令使用的寄存器
  /// @param reg_map 寄存器映射 (old_reg -> new_reg)
  virtual void replace_uses(const RegMap& reg_map) = 0;

  /// @brief 替换指令定义的寄存器
  /// @param reg_map 寄存器映射 (old_reg -> new_reg)
  virtual void replace_defs(const RegMap& reg_map) = 0;

  /// @brief 替换指令使用和定义的寄存器
  /// @param reg_map 寄存器映射 (old_reg -> new_reg)
  virtual void replace_all(const RegMap& reg_map){
    replace_uses(reg_map);
    replace_defs(reg_map);
  }
};

using InstPtr = std::shared_ptr<Inst>;

#define ASMDefine(x) \
  class x;           \
  using x##Ptr = std::shared_ptr<x>;

#include "asm.def"
// 算数指令
class Arith : public Inst {
 public:
  enum class Op {
    Add, Sub, Mul, Div, Rem, Slt, Sltu, Xor, Or, And,

  };

  Op binaryOp_to_op(BinaryOp op){
    switch(op){
      case BinaryOp::Add:
        return Op::Add;
      case BinaryOp::Sub:
        return Op::Sub;
      case BinaryOp::Mul:
        return Op::Mul;
      case BinaryOp::Div:
        return Op::Div;
      case BinaryOp::Mod:
        return Op::Rem;
      case BinaryOp::Lt:
        return Op::Slt;
      default:
        throw std::runtime_error("Unknown binary operator");
    }
  }

  Reg rd, rs1, rs2;
  Op op;

  Arith(Reg rd, Reg rs1, Reg rs2, Op op) : rd(rd), rs1(rs1), rs2(rs2), op(op){}
  Arith(Reg rd, Reg rs1, Reg rs2, BinaryOp op) : rd(rd), rs1(rs1), rs2(rs2), op(binaryOp_to_op(op)){}
  static ArithPtr create(Reg rd, Reg rs1, Reg rs2, Op op){
    return std::make_shared<Arith>(rd, rs1, rs2, op);
  }
  static ArithPtr create(Reg rd, Reg rs1, Reg rs2, BinaryOp op){
    return std::make_shared<Arith>(rd, rs1, rs2, op);
  }

  std::string to_string() const override {
    std::string op_str;
    switch(op){
      case Op::Add:
        op_str = "add";
        break;
      case Op::Sub:
        op_str = "sub";
        break;
      case Op::Mul:
        op_str = "mul";
        break;
      case Op::Div:
        op_str = "div";
        break;
      case Op::Rem:
        op_str = "rem";
        break;
      case Op::Slt:
        op_str = "slt";
        break;
      case Op::Sltu:
        op_str = "sltu";
        break;
      case Op::Xor:
        op_str = "xor";
        break;
      case Op::Or:
        op_str = "or";
        break;
      case Op::And:
        op_str = "and";
        break;
    }
    return op_str + " " + rd.name + ", " + rs1.name + ", " + rs2.name;
  }

  std::set<Reg> get_uses() const override { return {rs1, rs2}; }
  std::set<Reg> get_defs() const override { return {rd}; }
  void replace_uses(const RegMap& reg_map) override {
    if(reg_map.find(rs1) != reg_map.end()){
      rs1 = reg_map.at(rs1);
    }
    if(reg_map.find(rs2) != reg_map.end()){
      rs2 = reg_map.at(rs2);
    }
  }
  void replace_defs(const RegMap& reg_map) override {
    if(reg_map.find(rd) != reg_map.end()){
      rd = reg_map.at(rd);
    }
  }
};

// 算数立即数指令
class ArithImm : public Inst {
 public:
  enum class Op {
    Addi, Xori, Sltiu,

  };

  Reg rd, rs1;
  int imm;
  Op op;

  ArithImm(Reg rd, Reg rs1, int imm, Op op)
      : rd(rd), rs1(rs1), imm(imm), op(op){}

  static ArithImmPtr create(Reg rd, Reg rs1, int imm, Op op){
    return std::make_shared<ArithImm>(rd, rs1, imm, op);
  }

  std::string to_string() const override {
    std::string op_str;
    switch(op){
      case Op::Addi:
        op_str = "addi";
        break;
      case Op::Xori:
        op_str = "xori";
        break;
      case Op::Sltiu:
        op_str = "sltiu";
        break;
    }
    return op_str + " " + rd.name + ", " + rs1.name + ", " +
           std::to_string(imm);
  }

  std::set<Reg> get_uses() const override { return {rs1}; }
  std::set<Reg> get_defs() const override { return {rd}; }
  void replace_uses(const RegMap& reg_map) override {
    if(reg_map.find(rs1) != reg_map.end()){
      rs1 = reg_map.at(rs1);
    }
  }
  void replace_defs(const RegMap& reg_map) override {
    if(reg_map.find(rd) != reg_map.end()){
      rd = reg_map.at(rd);
    }
  }
};

class Mv : public Inst {
 public:
  Reg rd, rs;

  Mv(Reg rd, Reg rs) : rd(rd), rs(rs){}
  static MvPtr create(Reg rd, Reg rs){ return std::make_shared<Mv>(rd, rs); }

  std::string to_string() const override {
    return "mv " + rd.name + ", " + rs.name;
  }

  std::set<Reg> get_uses() const override { return {rs}; }
  std::set<Reg> get_defs() const override { return {rd}; }
  void replace_uses(const RegMap& reg_map) override {
    if(reg_map.find(rs) != reg_map.end()){
      rs = reg_map.at(rs);
    }
  }
  void replace_defs(const RegMap& reg_map) override {
    if(reg_map.find(rd) != reg_map.end()){
      rd = reg_map.at(rd);
    }
  }
};

class Li : public Inst {
 public:
  Reg rd;
  int imm;

  Li(Reg rd, int imm) : rd(rd), imm(imm){}
  static LiPtr create(Reg rd, int imm){ return std::make_shared<Li>(rd, imm); }

  std::string to_string() const override {
    return "li " + rd.name + ", " + std::to_string(imm);
  }

  std::set<Reg> get_uses() const override { return {}; }
  std::set<Reg> get_defs() const override { return {rd}; }
  void replace_uses(const RegMap& reg_map) override {}
  void replace_defs(const RegMap& reg_map) override {
    if(reg_map.find(rd) != reg_map.end()){
      rd = reg_map.at(rd);
    }
  }
};

class La : public Inst {
 public:
  Reg rd;
  std::string symbol;

  La(Reg rd, std::string symbol) : rd(rd), symbol(std::move(symbol)){}
  static LaPtr create(Reg rd, std::string symbol){
    return std::make_shared<La>(rd, std::move(symbol));
  }

  std::string to_string() const override { return "la " + rd.name + ", " + symbol; }

  std::set<Reg> get_uses() const override { return {}; }
  std::set<Reg> get_defs() const override { return {rd}; }
  void replace_uses(const RegMap& reg_map) override {}
  void replace_defs(const RegMap& reg_map) override {
    if(reg_map.find(rd) != reg_map.end()){
      rd = reg_map.at(rd);
    }
  }
};

// Memory 相关指令
// rd = M[rs1 + offset]
class Load : public Inst {
 public:
  Reg rd, rs1;
  int offset;

  Load(Reg rd, Reg rs1, int offset) : rd(rd), rs1(rs1), offset(offset){}
  static LoadPtr create(Reg rd, Reg rs1, int offset){
    return std::make_shared<Load>(rd, rs1, offset);
  }

  std::string to_string() const override {
    return "lw " + rd.name + ", " + std::to_string(offset) + "(" + rs1.name +
           ")";
  }

  std::set<Reg> get_uses() const override { return {rs1}; }
  std::set<Reg> get_defs() const override { return {rd}; }
  void replace_uses(const RegMap& reg_map) override {
    if(reg_map.find(rs1) != reg_map.end()){
      rs1 = reg_map.at(rs1);
    }
  }
  void replace_defs(const RegMap& reg_map) override {
    if(reg_map.find(rd) != reg_map.end()){
      rd = reg_map.at(rd);
    }
  }
};

// M[rs1 + offset] = rs2
class Store : public Inst {
 public:
  Reg rs1, rs2;
  int offset;

  Store(Reg rs1, Reg rs2, int offset) : rs1(rs1), rs2(rs2), offset(offset){}
  Store(IR::IdPtr rs1, IR::IdPtr rs2, int offset)
      : rs1(rs1), rs2(rs2), offset(offset){}
  static StorePtr create(Reg rs1, Reg rs2, int offset){
    return std::make_shared<Store>(rs1, rs2, offset);
  }
  static StorePtr create(IR::IdPtr rs1, IR::IdPtr rs2, int offset){
    return std::make_shared<Store>(rs1, rs2, offset);
  }

  std::string to_string() const override {
    return "sw " + rs2.name + ", " + std::to_string(offset) + "(" + rs1.name +
           ")";
  }

  std::set<Reg> get_uses() const override { return {rs1, rs2}; }
  std::set<Reg> get_defs() const override { return {}; }
  void replace_uses(const RegMap& reg_map) override {
    if(reg_map.find(rs1) != reg_map.end()){
      rs1 = reg_map.at(rs1);
    }
    if(reg_map.find(rs2) != reg_map.end()){
      rs2 = reg_map.at(rs2);
    }
  }
  void replace_defs(const RegMap& reg_map) override {}
};

// 跳转指令
class Branch : public Inst {
 public:
  enum class Op { Bnez, Beqz };


  Reg rs;
  std::string label;
  Op op;

  Branch(Reg rs, std::string label, Op op)
      : rs(rs), label(std::move(label)), op(op){}
  static BranchPtr create(Reg rs, std::string label, Op op){
    return std::make_shared<Branch>(rs, std::move(label), op);
  }

  std::string to_string() const override {
    return (op == Op::Bnez ? "bnez " : "beqz ") + rs.name + ", " + label;
  }

  std::set<Reg> get_uses() const override { return {rs}; }
  std::set<Reg> get_defs() const override { return {}; }
  void replace_uses(const RegMap& reg_map) override {
    if(reg_map.find(rs) != reg_map.end()){
      rs = reg_map.at(rs);
    }
  }
  void replace_defs(const RegMap& reg_map) override {}
};

class Jump : public Inst {
 public:
  std::string label;

  Jump(std::string label) : label(label){}
  Jump(IR::IdPtr label) : label(label->name){}
  static JumpPtr create(std::string label){
    return std::make_shared<Jump>(label);
  }
  static JumpPtr create(IR::IdPtr label){
    return std::make_shared<Jump>(label);
  }

  std::string to_string() const override { return "j " + label; }

  std::set<Reg> get_uses() const override { return {}; }
  std::set<Reg> get_defs() const override { return {}; }
  void replace_uses(const RegMap& reg_map) override {}
  void replace_defs(const RegMap& reg_map) override {}
};

// 函数指令
class Call : public Inst {
 public:
  std::string func;

  Call(std::string func) : func(func){}
  Call(IR::IdPtr func) : func(func->name){}
  static CallPtr create(std::string func){
    return std::make_shared<Call>(func);
  }
  static CallPtr create(IR::IdPtr func){ return std::make_shared<Call>(func); }

  std::string to_string() const override { return "call " + func; }

  std::set<Reg> get_uses() const override {
    return {Reg::a0, Reg::a1, Reg::a2, Reg::a3, Reg::a4, Reg::a5, Reg::a6, Reg::a7};

  }
  std::set<Reg> get_defs() const override {
    // 调用者保存寄存器和返回值寄存器
    return {Reg::ra, Reg::t0, Reg::t1, Reg::t2, Reg::t3, Reg::t4, Reg::t5, Reg::t6, Reg::a0, Reg::a1, Reg::a2, Reg::a3, Reg::a4, Reg::a5, Reg::a6, Reg::a7};

  }
  void replace_uses(const RegMap& reg_map) override {}
  void replace_defs(const RegMap& reg_map) override {}
};

class Ret : public Inst {
 public:
  Ret(){}
  static RetPtr create(){ return std::make_shared<Ret>(); }

  std::string to_string() const override { return "ret"; }

  std::set<Reg> get_uses() const override {
    return {Reg::a0, Reg::ra};  // 返回值寄存器和返回地址
  }
  std::set<Reg> get_defs() const override { return {}; }
  void replace_uses(const RegMap& reg_map) override {}
  void replace_defs(const RegMap& reg_map) override {}
};

// 标签
class Label : public Inst {
 public:
  std::string label;

  Label(std::string label) : label(label){}
  Label(IR::IdPtr label) : label(label->name){}
  static LabelPtr create(std::string label){
    return std::make_shared<Label>(label);
  }
  static LabelPtr create(IR::IdPtr label){
    return std::make_shared<Label>(label);
  }

  std::string to_string() const override { return label + ":"; }

  std::set<Reg> get_uses() const override { return {}; }
  std::set<Reg> get_defs() const override { return {}; }
  void replace_uses(const RegMap& reg_map) override {}
  void replace_defs(const RegMap& reg_map) override {}
};

using Code = std::list<std::shared_ptr<Inst>>;

class BasicBlock;
using BasicBlockPtr = std::shared_ptr<BasicBlock>;
class BasicBlock {
 public:
  std::string label;
  Code code;

  BasicBlock(std::string label) : label(label){}
  BasicBlock(std::string label, Code code) : label(label), code(code){}
  static BasicBlockPtr create(std::string label){
    return std::make_shared<BasicBlock>(label);
  }
};

class Function;
using FunctionPtr = std::shared_ptr<Function>;
class Function {
 public:
  std::string name;
  std::vector<BasicBlockPtr> blocks;
  std::vector<Reg> temps;

  std::unordered_map<std::string, int> var_offset;

  /// @brief stack size for temporary variables, in bytes
  int temp_stack_size = 0;

  /// @brief stack size for saved registers, in bytes
  int reg_stack_size = 0;

  /// @brief map virtual registers to physical registers
  ASM::RegMap reg_map;

  Function(std::string name) : name(name){}
  Function(std::string name, std::vector<IR::IdPtr> temps) : name(name){
    for(auto temp : temps){
      this->temps.push_back(Reg(temp->name));
    }
  }
  Function(std::string name, std::vector<BasicBlockPtr> blocks)
      : name(name), blocks(blocks){}

  static FunctionPtr create(std::string name){
    return std::make_shared<Function>(name);
  }
  static FunctionPtr create(std::string name, std::vector<IR::IdPtr> temps){
    return std::make_shared<Function>(name, temps);
  }

  /// @brief allocate space for temporary variables
  /// @param size size of the variable, in bytes
  /// @return the offset from sp
  inline int alloc_temp(IR::IdPtr addr, int size = 4){
    var_offset[addr->name] = temp_stack_size;
    int curr_offset = temp_stack_size;
    temp_stack_size += size;
    return curr_offset;
  }

  /// @brief allocate space for saved registers
  /// @param size size of the register, in bytes
  /// @return the offset from fp
  inline int alloc_reg(int size){
    reg_stack_size += size;
    int fp_offset = -reg_stack_size;
    return fp_offset;
  }
};

class Module {
 public:
  struct Global {
    std::string name;
    int length = 0;
    std::vector<int> inits;
  };

  std::vector<Global> globals;
  std::vector<FunctionPtr> functions;

  Module() = default;
  Module(std::vector<FunctionPtr> functions) : functions(functions){}
};

}  // namespace ASM

inline std::ostream& operator<<(std::ostream& os, const ASM::Code& code){
  for(const auto& inst : code){
    if(auto label = std::dynamic_pointer_cast<ASM::Label>(inst)){
      os << label->to_string() << std::endl;
    }
    else{
      os << "    " << inst->to_string() << std::endl;
    }
  }
  return os;
}

#endif  // CODEGEN_ASM_HPP

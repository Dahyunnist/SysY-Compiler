#include "ir_translator.hpp"
#include "semantic/type.hpp"

#include <algorithm>
#include <cassert>

#define TRANSLATE_NODE(type)                                 \
  if (auto n = std::dynamic_pointer_cast<AST::type>(node)) { \
    return translate##type(n);                               \
  }

void IRTranslator::translate(AST::NodePtr node) {
  // 递归翻译 AST 的每个节点
  // 如果你添加了新的 AST 节点类型，记得在这里添加对应的翻译函数
  TRANSLATE_NODE(CompUnit)
  TRANSLATE_NODE(FuncDef)
  TRANSLATE_NODE(Block)
  TRANSLATE_NODE(VarDecl)
  TRANSLATE_NODE(VarDef)
  TRANSLATE_NODE(AssignStmt)
  TRANSLATE_NODE(ReturnStmt)
  TRANSLATE_NODE(IfStmt)
  TRANSLATE_NODE(WhileStmt)
  TRANSLATE_NODE(EmptyStmt)
  translateExp(node);
}

IR::ValuePtr IRTranslator::translateExp(AST::NodePtr node) {
  TRANSLATE_NODE(BinaryExp)
  TRANSLATE_NODE(UnaryExp)
  TRANSLATE_NODE(FuncCall)
  TRANSLATE_NODE(IntConst)
  TRANSLATE_NODE(LVal)

  ASSERT(false,
         "Unknown AST node type " + node->to_string() + " in IR translation");
}

void IRTranslator::translateCompUnit(AST::CompUnitPtr node) {
  for (auto& unit : node->units) {
    if(auto decl = std::dynamic_pointer_cast<AST::VarDecl>(unit)){
      for(auto& def : decl->defs){
        translateGlobalVarDef(def, decl->btype);
      }
    }
    else{
      translate(unit);
    }
  }
}

namespace {

  IR::ValuePtr global_scalar_value(AST::NodePtr val) {
    if (auto c = std::dynamic_pointer_cast<AST::IntConst>(val)) {
      return IR::Value::create(c->value);
    }
    ASSERT(false, "global array init must be constant");
    return IR::Value::create(0);
  }
  
}  // namespace

void IRTranslator::translateGlobalVarDef(AST::VarDefPtr node, BasicType btype) {
  (void)btype;
  ASSERT(node->symbol && node->symbol->is_global, "global var expected");
  auto gid = IR::Id::create(node->symbol->unique_name, IR::IdType::GLOBAL);
  int len = 1;
  std::vector<IR::ValuePtr> inits;

  if (node->array_dims) {
    len = array_elem_count(*node->array_dims);
    inits.assign(len, IR::Value::create(0));
    if (node->init) {
      size_t filled = 0;
      fill_global_init_list(node->init, *node->array_dims, 0,
                            static_cast<size_t>(len), filled, inits);
    }
  } else {
    len = 1;
    if (node->init) {
      inits.push_back(global_scalar_value(node->init));
    }
  }

  module->globals.push_back(
      IR::Global::create(gid, BasicType::Int, len, inits));
}

void IRTranslator::translateFuncDef(AST::FuncDefPtr node) {
  bb_table.clear();
  temp_count = 0;
  label_count = 0;

  auto fn = IR::Function::create(IR::Id::create(node->name, IR::IdType::GLOBAL),
                                 node->return_btype);
  current_fn = fn;

  // 填形参列表
  if(node->func_params){
    for(auto param : node->func_params->params){
      auto pid = IR::Id::create(param->ident, IR::IdType::PARAM);
      fn->params.push_back({pid, accipit_param_type(param->symbol->type)});
    }
  }

  auto entry_bb = push_bb(entry_label);
  current_bb = entry_bb;
  auto exit_bb = IR::BasicBlock::create(exit_label);
  bb_table[exit_label] = exit_bb;

  if (node->return_btype == BasicType::Int) {
    fn->allocs.push_back(IR::Alloc::create(ret_addr, BasicType::Int, 1));
    exit_bb->insts.push_back(IR::Load::create(ret_value, ret_addr));
    exit_bb->insts.push_back(IR::Return::create(IR::Value::create(ret_value)));
  } else {
    exit_bb->insts.push_back(IR::Return::create());
  }
  
  if (node->func_params) {
    for (auto& param : node->func_params->params) {
      auto addr = mk_var_addr(param->symbol->unique_name);
      fn->allocs.push_back(IR::Alloc::create(addr, BasicType::Int, 1));
      auto pid = IR::Id::create(param->ident, IR::IdType::PARAM);
      auto recv = new_temp();
      push_inst(IR::Store::create(recv, IR::Value::create(pid), addr));
    }
  }

  translate(node->block);

  ensure_bb_has_terminator();

  fn->body->bbs.push_back(exit_bb);
  fn->body->bbs[0]->insts.splice(fn->body->bbs[0]->insts.begin(), fn->allocs);
  module->functions.push_back(fn);
}

void IRTranslator::translateBlock(AST::BlockPtr node) {
  for (auto& stmt : node->stmts) {
    translate(stmt);
  }
}

void IRTranslator::translateVarDecl(AST::VarDeclPtr node) {
  for (auto& def : node->defs) {
    if(def->symbol && def->symbol->is_global){
      translateGlobalVarDef(def, node->btype);
    }
    else{
      translateVarDef(def);
    }
  }
}

void IRTranslator::translateVarDef(AST::VarDefPtr node) {
  // 假设你已经在语义分析阶段为每个变量生成了一个唯一的名称
  // 如果是局部变量，只需要为每一个局部变量分配一个栈上的空间
  ASSERT(node->symbol != nullptr, "Variable has no symbol");
  ASSERT(!node->symbol->unique_name.empty(), "Variable has no unique name");
  IR::IdPtr var_addr = lookup_addr(node->symbol);
  
  if(!node->array_dims){
    current_fn->allocs.push_back(IR::Alloc::create(var_addr, BasicType::Int, 1));
    if(node->init){
      IR::ValuePtr value = translateExp(node->init);
      IR::IdPtr recv = new_temp();
      push_inst(IR::Store::create(recv, value, var_addr));
    }
    return;
  }
  int n = array_elem_count(*node->array_dims);
  current_fn->allocs.push_back(IR::Alloc::create(var_addr, BasicType::Int, n));
  for (int i = 0; i < n; ++i) {
    store_init_scalar(var_addr, *node->array_dims, static_cast<size_t>(i),
                      IR::Value::create(0));
  }
  if (node->init) {
    emit_array_init(var_addr, *node->array_dims, node->init);
  }
    

// 为了实现数组，你需要进一步完善这个函数
// #warning IRTranslator::translateVarDef array not implemented
}

void IRTranslator::translateAssignStmt(AST::AssignStmtPtr node) {
  // 翻译左值和右值
  // 因为左值一定是个变量，对变量的赋值在Accipit中对应对地址的Store
  // 而右值是一个表达式，可以规约到一个Value
  auto addr_val = translateLVal(node->lval, true);
  auto addr = std::dynamic_pointer_cast<IR::Id>(addr_val->value);
  auto recv = new_temp();
  IR::ValuePtr rhs = translateExp(node->exp);
  push_inst(IR::Store::create(recv, rhs, addr));

// #warning Not implemented: IRTranslator::translateAssignStmt
}

void IRTranslator::translateReturnStmt(AST::ReturnStmtPtr node) {
  // 如果有返回值
  // 需要将返回值存入 ret_addr
  // 跳转到出口并添加BasicBlock的跳转关系
  if(node->exp){
    IR::ValuePtr value = translateExp(node->exp);
    IR::IdPtr recv = new_temp();
    push_inst(IR::Store::create(recv, value, ret_addr));
    // add_bb_edge(current_bb, bb_table[exit_label]);
  }
  finish_bb_with_jmp(exit_label);

// #warning Not implemented: IRTranslator::translateReturnStmt
}

IR::ValuePtr IRTranslator::translateLVal(AST::LValPtr node, bool want_addr) {
  // 如果该LVal是整形，请从对应的地址load需要的局部变量
  // 否则，只需要返回该变量的地址
  // ASSERT(node->symbol != nullptr, "Variable has no symbol");
  // ASSERT(!node->symbol->unique_name.empty(), "Variable has no unique name");
  // IR::IdPtr addr = mk_var_addr(node->symbol->unique_name);
  // IR::IdPtr recv = new_temp();
  // push_inst(IR::Load::create(recv, addr));
  // return IR::Value::create(recv);

// #warning Not implemented: IRTranslator::translateLVal
  auto sym = node->symbol;
  auto base = lookup_addr(sym);
  auto arr = std::dynamic_pointer_cast<ArrayType>(sym->type);

  bool is_array_param = arr && !arr->dims.empty() && arr->dims[0] < 0;
  IR::IdPtr cur = base;
  if (is_array_param) {
    cur = IR::Id::create(node->ident, IR::IdType::PARAM);
  }

  if (!arr || node->indices.empty()) {
    if (want_addr) {
      return IR::Value::create(cur);
    }
    auto recv = new_temp();
    push_inst(IR::Load::create(recv, cur));
    return IR::Value::create(recv);
  }
  std::vector<IR::OffsetDim> offset_dims;
  for (size_t i = 0; i < node->indices.size(); ++i) {
    auto idx_val = translateExp(node->indices[i]);
    int bound = arr->dims[i];
    if (bound > 0) {
      offset_dims.emplace_back(idx_val, bound);
    } else {
      offset_dims.emplace_back(idx_val);
    }
  }
  // 子数组传参：a[2] 要变成 offset [2<4], [0<2]，不能只写 [2<4]
  if (want_addr && node->indices.size() < arr->dims.size()) {
    for (size_t j = node->indices.size(); j < arr->dims.size(); ++j) {
      int bound = arr->dims[j];
      if (bound > 0) {
        offset_dims.emplace_back(IR::Value::create(0), bound);
      } else {
        offset_dims.emplace_back(IR::Value::create(0));
      }
    }
  }
  auto recv = new_temp();
  push_inst(IR::Offset::create(recv, BasicType::Int, cur, std::move(offset_dims)));
  cur = recv;

  if (want_addr) {
    return IR::Value::create(cur);
  }
  recv = new_temp();
  push_inst(IR::Load::create(recv, cur));
  return IR::Value::create(recv);

}

IR::ValuePtr IRTranslator::translateBinaryExp(AST::BinaryExpPtr node) {
  ASSERT(node->op != BinaryOp::LAnd && node->op != BinaryOp::LOr, "LAnd/LOr operation must use translateCond");
  auto left_value = translateExp(node->left);
  auto right_value = translateExp(node->right);
  auto recv = new_temp();
  push_inst(IR::BinExpr::create(recv, node->op, std::move(left_value),
                                std::move(right_value)));
  return IR::Value::create(recv);
}

IR::ValuePtr IRTranslator::translateUnaryExp(AST::UnaryExpPtr node) {
  // 如果是+ 直接忽略并翻译内部表达式
  // 如果是- ! 翻译内部表达式后多加一条指令计算
  if(node->op == UnaryOp::Pos){
    return translateExp(node->exp);
  }
  auto v = translateExp(node->exp);
  auto recv = new_temp();
  if(node->op == UnaryOp::Neg){
    push_inst(IR::BinExpr::create(recv, BinaryOp::Sub, zero_value, v));
  }
  else{
    push_inst(IR::BinExpr::create(recv, BinaryOp::Eq, v, zero_value));
  }
  return IR::Value::create(recv);

// #warning Not implemented: IRTranslator::translateUnaryExp
}

IR::ValuePtr IRTranslator::translateIntConst(AST::IntConstPtr node) {
  IR::ConstPtr value = IR::Const::create(node->value);
  return IR::Value::create(value);
}

IR::ValuePtr IRTranslator::translateFuncCall(AST::FuncCallPtr node) {
  // 翻译所有参数获取应当传递的Value
  // 构造被调用函数的符号
  // 用所有Value调用该函数
  std::vector<IR::ValuePtr> args;
  auto func_type = std::dynamic_pointer_cast<FuncType>(node->symbol->type);
  for(size_t i = 0; i < node->args.size(); ++i){
    if (std::dynamic_pointer_cast<ArrayType>(func_type->param_types[i])) {
      auto lv = std::dynamic_pointer_cast<AST::LVal>(node->args[i]);
      ASSERT(lv, "array arg must be lval");
      args.push_back(translateLVal(lv, true));
    }
    else{
      args.push_back(translateExp(node->args[i]));
    }
  }
  auto func_id = IR::Id::create(node->name, IR::IdType::GLOBAL);
  auto recv = new_temp();
  push_inst(IR::Call::create(recv, func_id, args));

  if(func_type->return_type->compatible(PrimitiveType::Void)){
    return IR::Value::unit_value;
  }
  return IR::Value::create(recv);
// #warning Not implemented: IRTranslator::translateFuncCall
}


void IRTranslator::ensure_bb_has_terminator() {
  if (current_bb->insts.empty()) {
    finish_bb_with_jmp(exit_label);
    return;
  }
  auto last = current_bb->insts.back();
  if (!std::dynamic_pointer_cast<IR::Branch>(last) &&
      !std::dynamic_pointer_cast<IR::Jmp>(last) &&
      !std::dynamic_pointer_cast<IR::Return>(last)) {
    finish_bb_with_jmp(exit_label);
  }
}

std::string IRTranslator::accipit_param_type(const TypePtr& t){
  if(std::dynamic_pointer_cast<ArrayType>(t)){
    return "i32*";
  }
  return "i32";
}  // i32 / i32*

IRTranslator::SubarrayChoice IRTranslator::pick_subarray_block(
  size_t filled, const std::vector<int>& dims, size_t dim_begin) const {
for (size_t i = dim_begin + 1; i < dims.size(); ++i) {
  size_t subarr_size = 1;
  for (size_t j = i; j < dims.size(); ++j) {
    subarr_size *= static_cast<size_t>(dims[j]);
  }
  if (filled % subarr_size == 0) {
    return {i, subarr_size};
  }
}
return {dims.size(), 0};
}

void IRTranslator::store_init_scalar(IR::IdPtr base, const std::vector<int>& dims,
                                   size_t flat_index, IR::ValuePtr val) {
int total = array_elem_count(dims);
auto recv = new_temp();
std::vector<IR::OffsetDim> offset_dims;
offset_dims.emplace_back(IR::Value::create(static_cast<int>(flat_index)), total);
push_inst(IR::Offset::create(recv, BasicType::Int, base, std::move(offset_dims)));
auto st_recv = new_temp();
push_inst(IR::Store::create(st_recv, val, recv));
}

void IRTranslator::fill_array_init_list(IR::IdPtr base, const std::vector<int>& dims,
                                      AST::NodePtr init_node, size_t dim_begin,
                                      size_t block_size, size_t& filled) {
size_t block_begin = filled;
size_t block_end = block_begin + block_size;

auto list = std::dynamic_pointer_cast<AST::InitValList>(init_node);
ASSERT(list, "array init must be list");

for (auto& val : list->vals) {
  ASSERT(filled < block_end, "excess initializers");

  if (auto sub_list = std::dynamic_pointer_cast<AST::InitValList>(val)) {
    size_t local_filled = filled - block_begin;
    auto choice = pick_subarray_block(local_filled, dims, dim_begin);
    ASSERT(choice.block_size > 0, "excess initializers");
    fill_array_init_list(base, dims, sub_list, choice.dim_index,
                         choice.block_size, filled);
    continue;
  }

  if (!val) {
    size_t local_filled = filled - block_begin;
    auto choice = pick_subarray_block(local_filled, dims, dim_begin);
    ASSERT(choice.block_size > 0, "excess initializers");
    size_t zero_begin = filled;
    filled += choice.block_size;
    for (size_t k = zero_begin; k < filled; ++k) {
      store_init_scalar(base, dims, k, IR::Value::create(0));
    }
    continue;
  }

  store_init_scalar(base, dims, filled, translateExp(val));
  filled += 1;
  }
  for (size_t k = filled; k < block_end; ++k) {
    store_init_scalar(base, dims, k, IR::Value::create(0));
  }
  filled = block_end;
}

void IRTranslator::fill_global_init_list(AST::NodePtr init_node,
                                       const std::vector<int>& dims,
                                       size_t dim_begin, size_t block_size,
                                       size_t& filled,
                                       std::vector<IR::ValuePtr>& out) {
  size_t block_begin = filled;
  size_t block_end = block_begin + block_size;

  auto list = std::dynamic_pointer_cast<AST::InitValList>(init_node);
  ASSERT(list, "array init must be list");

  for (auto& val : list->vals) {
    ASSERT(filled < block_end, "excess initializers");

    if (auto sub_list = std::dynamic_pointer_cast<AST::InitValList>(val)) {
      size_t local_filled = filled - block_begin;
      auto choice = pick_subarray_block(local_filled, dims, dim_begin);
      ASSERT(choice.block_size > 0, "excess initializers");
      fill_global_init_list(sub_list, dims, choice.dim_index, choice.block_size,
                            filled, out);
      continue;
    }

    if (!val) {
      size_t local_filled = filled - block_begin;
      auto choice = pick_subarray_block(local_filled, dims, dim_begin);
      ASSERT(choice.block_size > 0, "excess initializers");
      size_t zero_begin = filled;
      filled += choice.block_size;
      for (size_t k = zero_begin; k < filled; ++k) {
        out[k] = IR::Value::create(0);
      }
      continue;
    }

    out[filled] = global_scalar_value(val);
    filled += 1;
  }
  filled = block_end;
}

size_t IRTranslator::emit_array_init(IR::IdPtr base, const std::vector<int>& dims, AST::NodePtr init, size_t flat_index) {
  if (auto c = std::dynamic_pointer_cast<AST::IntConst>(init)) {
    store_init_scalar(base, dims, 0, IR::Value::create(c->value));
    return 1;
  }               
  (void)flat_index;
  if (!init) {
    return 0;
  }
  size_t filled = 0;
  fill_array_init_list(base, dims, init, 0,
                      static_cast<size_t>(array_elem_count(dims)), filled);
  return filled;
}

void IRTranslator::translateCond(AST::NodePtr cond, IR::IdPtr true_label, IR::IdPtr false_label) {
  if (auto bin = std::dynamic_pointer_cast<AST::BinaryExp>(cond)) {
    if (bin->op == BinaryOp::LAnd) {
      auto mid = new_label();
      push_bb(mid);  // 先创建块并登记
      translateCond(bin->left, mid, false_label);
      current_bb = bb_table[mid];
      translateCond(bin->right, true_label, false_label);
      return;
    }
    if (bin->op == BinaryOp::LOr) {
      auto mid = new_label();
      push_bb(mid);
      translateCond(bin->left, true_label, mid);
      current_bb = bb_table[mid];
      translateCond(bin->right, true_label, false_label);
      return;
    }
    // 关系运算 / 算术比较
    auto v = translateExp(cond);
    push_inst(IR::Branch::create(v, true_label, false_label));
    add_bb_edge(current_bb, bb_table[true_label]);
    add_bb_edge(current_bb, bb_table[false_label]);
    return;
  }
  // if (x) → x != 0
  auto v = translateExp(cond);
  auto recv = new_temp();
  push_inst(IR::BinExpr::create(recv, BinaryOp::Ne, v, zero_value));
  push_inst(IR::Branch::create(IR::Value::create(recv), true_label, false_label));
  add_bb_edge(current_bb, bb_table[true_label]);
  add_bb_edge(current_bb, bb_table[false_label]);
}

void IRTranslator::translateIfStmt(AST::IfStmtPtr node) {
  auto l_true = new_label();
  auto l_exit = new_label();

  push_bb(l_true);
  push_bb(l_exit);

  IR::IdPtr l_false;
  if (node->else_stmt) {
    l_false = new_label();
    push_bb(l_false);
  }

  translateCond(node->cond, l_true, node->else_stmt ? l_false : l_exit);

  current_bb = bb_table[l_true];
  translate(node->stmt);
  if (!bb_has_terminator(current_bb)) {
    finish_bb_with_jmp(l_exit);
  }

  if (node->else_stmt) {
    current_bb = bb_table[l_false];
    translate(node->else_stmt);
    if (!bb_has_terminator(current_bb)) {
      finish_bb_with_jmp(l_exit);
    }
  }

  current_bb = bb_table[l_exit];
}

void IRTranslator::translateWhileStmt(AST::WhileStmtPtr node) {
  auto l_cond = new_label();
  auto l_body = new_label();
  auto l_exit = new_label();

  push_bb(l_cond);
  push_bb(l_body);
  push_bb(l_exit);

  finish_bb_with_jmp(l_cond);

  current_bb = bb_table[l_cond];
  translateCond(node->cond, l_body, l_exit);

  current_bb = bb_table[l_body];
  translate(node->stmt);
  if (!bb_has_terminator(current_bb)) {
    finish_bb_with_jmp(l_cond);
  }

  current_bb = bb_table[l_exit];
}

void IRTranslator::translateEmptyStmt(AST::EmptyStmtPtr node) {}
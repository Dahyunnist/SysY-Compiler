#include "type_checker.hpp"

#include "common.hpp"

TypeChecker::TypeChecker() {
  // 你需要在这里对 symbol_table 进行初始化
  // 插入一些内置函数，如 read 和 write
  this->symbol_table.add_symbol("read", FuncType::create(PrimitiveType::Int, {}));
  this->symbol_table.add_symbol("write", FuncType::create(PrimitiveType::Void, {PrimitiveType::Int}));
  current_func_ret_type = PrimitiveType::create(BasicType::Unknown);
// #warning Not implemented: TypeChecker::TypeChecker
}

TypePtr TypeChecker::check(AST::NodePtr node) {
#define CHECK_NODE(type)                                     \
  if (auto n = std::dynamic_pointer_cast<AST::type>(node)) { \
    return check##type(n);                                   \
  }

  // 递归检查 AST 的每个节点
  // 如果你添加了新的 AST 节点类型，记得在这里添加对应的检查函数
  CHECK_NODE(CompUnit)
  CHECK_NODE(FuncDef)
  CHECK_NODE(VarDecl)
  CHECK_NODE(Block)
  CHECK_NODE(AssignStmt)
  CHECK_NODE(ReturnStmt)
  CHECK_NODE(LVal)
  CHECK_NODE(IntConst)
  CHECK_NODE(FuncCall)
  CHECK_NODE(UnaryExp)
  CHECK_NODE(BinaryExp)
  CHECK_NODE(FuncFParam)
  CHECK_NODE(FuncFParams)
  CHECK_NODE(VarDef)
  CHECK_NODE(EmptyStmt)
  CHECK_NODE(IfStmt)
  CHECK_NODE(WhileStmt)
  CHECK_NODE(InitValList)

// #warning Add more AST node types if needed

#undef CHECK_NODE

  ASSERT(false, "Unknown AST node type " + node->to_string() +
                    " in type checking at line " +
                    std::to_string(node->lineno));
}

TypePtr TypeChecker::checkCompUnit(AST::CompUnitPtr node) {
  for (auto& unit : node->units) {
    check(unit);
  }
  return nullptr;
}

TypePtr TypeChecker::checkFuncDef(AST::FuncDefPtr node) {
  // 在这个函数中，你需要判断函数是否已经被定义过
  // 如果函数已经被定义过，你需要报错
  // 否则，你需要将函数插入符号表，并在符号表中创建一个新的作用域
  // 再将函数参数也插入符号表，并将符号表中对应的 symbol 挂到 FuncDef 节点上
  // 最后检查函数体的语句块

// #warning Not implemented: TypeChecker::checkFuncDef
  auto it = symbol_table.find_symbol(node->name);
  if(it != nullptr){
    throw CompileError(ErrorCode::Redefinition, "Redefinition of function '" + node->name + "' at line " + std::to_string(node->lineno));
  }
  TypePtr ret_type = node->return_btype == BasicType::Int ? PrimitiveType::Int : PrimitiveType::Void;
  std::vector<TypePtr> param_types;
  if(node->func_params){
    for(auto& p : node->func_params->params){
      param_types.push_back(check(p));
    }
  }
  auto func_symbol = symbol_table.add_symbol(node->name, FuncType::create(ret_type, param_types));
  node->symbol = func_symbol;

  symbol_table.enter_scope();

  // 检查参数列表
  if(node->func_params){
    check(node->func_params);
  }

  // 更新当前存储的返回值类型，用于FuncCall检查
  TypePtr old_ret_type = current_func_ret_type;
  current_func_ret_type = ret_type;

  checkBlock(node->block, false);

  // 函数体内检查完后恢复返回值类型
  current_func_ret_type = old_ret_type;

  symbol_table.exit_scope();

  return nullptr;
}

TypePtr TypeChecker::checkVarDecl(AST::VarDeclPtr node) {
  for (auto var_def : node->defs) {
    checkVarDef(var_def, node->btype);
  }
  return nullptr;
}

TypePtr TypeChecker::checkVarDef(AST::VarDefPtr node, BasicType var_type) {
  // 你需要判断变量是否已经被定义过，并更新符号表
  auto type = PrimitiveType::create(var_type);
  // 判断变量是否已经被定义过
  // 如果有初始化表达式，你需要检查初始化表达式的类型是否和变量类型相同
  // 如果是数组，你还需要检查初始化表达式和数组的维度是否匹配，是否有溢出的情况
  // 将变量插入符号表，并将符号表中的 symbol 挂到 VarDef 节点上
  if(symbol_table.find_symbol(node->ident, true) != nullptr){
    throw CompileError(ErrorCode::Redefinition, "Redefinition of variable '" + node->ident + "' at line " + std::to_string(node->lineno));
  }
  // 非数组变量
  if(!node->array_dims){
    auto var_symbol = symbol_table.add_symbol(node->ident, type);
    node->symbol = var_symbol;
    // 标量不允许列表初始化
    if(node->init){
      if (std::dynamic_pointer_cast<AST::InitValList>(node->init)) {
        throw CompileError(ErrorCode::ExcessInitializers, "excess elements in scalar initializer at line " + std::to_string(node->lineno));
      }
      TypePtr init_t = check(node->init);
      if (!init_t || !init_t->compatible(PrimitiveType::Int)) {
        throw CompileError(ErrorCode::IncompatibleConversion, "incompatible initializer for '" + node->ident + "' at line " + std::to_string(node->lineno));
      }
    }
  }
  // 数组变量
  else{
    auto array_type = ArrayType::create(type, *node->array_dims);
    auto var_symbol = symbol_table.add_symbol(node->ident, array_type);
    node->symbol = var_symbol;
    if(node->init){
      if(auto list = std::dynamic_pointer_cast<AST::InitValList>(node->init)){
        checkInitValList(list, array_type, node->lineno);
      }
      else{
        throw CompileError(ErrorCode::InvalidInitializer, "Array initializer must be an initializer list at line " + std::to_string(node->lineno));
      }
    }
  }
// #warning Not implemented: TypeChecker::checkVarDef
  return nullptr;
}

TypePtr TypeChecker::checkBlock(AST::BlockPtr node, bool new_scope) {
  // 检查块内的每个语句
  // 如果 new_scope 为 true
  // 你需要在进入和退出块时更新符号表，创建、销毁新的作用域
// #warning Not implemented: TypeChecker::checkBlock
  if(new_scope){
    symbol_table.enter_scope();
  }
  for(auto s : node->stmts){
    check(s);
  }
  if(new_scope){
    symbol_table.exit_scope();
  }
  return nullptr;
}

TypePtr TypeChecker::checkAssignStmt(AST::AssignStmtPtr node) {
  TypePtr lval_type = check(node->lval);
  TypePtr expr_type = check(node->exp);
  // 判断赋值号两边的类型是否相同
  // 我们实验中只支持 int 类型
  // 因此你需要判断 lval_type 和 expr_type 是否都为 int 类型
  if(std::dynamic_pointer_cast<ArrayType>(lval_type)){
    throw CompileError(ErrorCode::NotAssignable, "Array type is not assignable (at line " + std::to_string(node->lineno) + ")");
  }
  if(!lval_type || !expr_type || !lval_type->compatible(expr_type)){
    throw CompileError(ErrorCode::IncompatibleConversion, "Incompatible assignment at line " + std::to_string(node->lineno));
  }
// #warning Not implemented: TypeChecker::checkAssignStmt
  return lval_type;
}

TypePtr TypeChecker::checkReturnStmt(AST::ReturnStmtPtr node) {
  // 判断返回值类型是否和函数声明的返回值类型相同
  // 有返回表达式，检查表达式类型
  if(node->exp){
    TypePtr ret_type = check(node->exp);
    if(!current_func_ret_type->compatible(ret_type)){
      throw CompileError(ErrorCode::ReturnMismatch, "return type mismatch at line " + std::to_string(node->lineno));
    }
    return ret_type;
  }
  // 没有返回表达式，检查函数是不是void类型
  else{
    if(!current_func_ret_type->compatible(PrimitiveType::Void)){
      throw CompileError(ErrorCode::ReturnMismatch, "return type mismatch at line " + std::to_string(node->lineno));
    }
    return PrimitiveType::Void;
  }
  
// #warning Not implemented: TypeChecker::checkReturnStmt
}

TypePtr TypeChecker::checkLVal(AST::LValPtr node) {
  // 你需要在这里查找符号表，判断变量是否被定义过
  // 根据符号表中的信息设置 LVal 的类型
  // 若变量未定义，你需要报错
  // 否则，将符号表中的 symbol 挂到 LVal 节点上
  // 如果 LVal 是数组，你还需要根据下标索引来设置 LVal 的类型
  auto lval_symbol = symbol_table.find_symbol(node->ident);
  if(!lval_symbol){
    throw CompileError(ErrorCode::Undeclared, "Use of undeclared identifier '" + node->ident + "' at line " + std::to_string(node->lineno));
  }
  node->symbol = lval_symbol;
  TypePtr arr_type = lval_symbol->type;
  auto arr = std::dynamic_pointer_cast<ArrayType>(arr_type);
  // 如果lval存在下标，则可能为子数组或者数组元素类型，需要检查
  if(!node->indices.empty()){
    // 子数组维数不能超过原数组
    if(!arr || node->indices.size() > arr->dims.size()){
      throw CompileError(ErrorCode::NotSubscriptable, "Subscripted value is not an array at line " + std::to_string(node->lineno));
    }
    // 逐维检查左值下标类型
    size_t i;
    for(i = 0; i < node->indices.size(); i++){
      if(!node->indices[i] || !check(node->indices[i])->compatible(PrimitiveType::Int)){
        throw CompileError(ErrorCode::NotIntegerSubscript, "Array subscript is not an integer at line " + std::to_string(node->lineno));
      }
    }
    // 确定左值的具体类型是数组元素还是子数组
    if(node->indices.size() == arr->dims.size()){
      return arr->element_type;
    }
    else{
      return ArrayType::create(arr->element_type, std::vector<int>(arr->dims.begin()+i, arr->dims.end()));
    }
  }
// #warning Not implemented: TypeChecker::checkLVal
  // 你需要返回 LVal 的类型
  return lval_symbol->type;
}

TypePtr TypeChecker::checkIntConst(AST::IntConstPtr node) {
  // 整数常量的类型是 int
  return PrimitiveType::Int;
}

TypePtr TypeChecker::checkFuncCall(AST::FuncCallPtr node) {
  // 首先需要查找函数是否被定义过
  // 然后需要判断函数调用的参数个数和类型是否和声明一致
  // 最后设置函数调用表达式的类型为函数的返回值类型
  // 并将函数的 symbol 挂到 FuncCall 节点上
  auto func_symbol = symbol_table.find_symbol(node->name);
  if(!func_symbol){
    throw CompileError(ErrorCode::Undeclared, "Use of undeclared identifier '" + node->name + "' at line " + std::to_string(node->lineno));
  }
  auto func_type = std::dynamic_pointer_cast<FuncType>(func_symbol->type);
  if(!func_type){
    throw CompileError(ErrorCode::NotCallable, "Called object is not a function at line " + std::to_string(node->lineno));
  }
  if(node->args.size() != func_type->param_types.size()){
    throw CompileError(ErrorCode::ArityMismatch, "Function arguments number not matched at line " + std::to_string(node->lineno));
  }
  for(size_t i = 0; i < node->args.size(); i++){
    TypePtr arg_t = check(node->args[i]);
    if(!func_type->param_types[i]->compatible(arg_t)){
      throw CompileError(ErrorCode::IncompatibleConversion, "Function argument type mismatch at line " + std::to_string(node->lineno));
    }
  }
  node->symbol = func_symbol;
// #warning Not implemented: TypeChecker::checkFuncCall
  // 你需要返回函数调用表达式的类型
  return func_type->return_type;
}

TypePtr TypeChecker::checkUnaryExp(AST::UnaryExpPtr node) {
  TypePtr type = check(node->exp);
  // 一元表达式只支持 int 类型，因此你需要判断 type 是否为 int
  if(!type || !type->compatible(PrimitiveType::Int)){
    throw CompileError(ErrorCode::InvalidOperands, "Invalid operand to unary expression at line " + std::to_string(node->lineno));
  }
// #warning Not implemented: TypeChecker::checkUnaryExp
  return PrimitiveType::Int;
}

TypePtr TypeChecker::checkBinaryExp(AST::BinaryExpPtr node) {
  TypePtr left_type = check(node->left);
  TypePtr right_type = check(node->right);
  // 二元表达式只支持 int 类型，因此你需要判断左右表达式的类型是否为 int
  if(!left_type || !left_type->compatible(PrimitiveType::Int) || !right_type || !right_type->compatible(PrimitiveType::Int)){
    throw CompileError(ErrorCode::InvalidOperands, "Invalid operand to binary expression at line " + std::to_string(node->lineno));
  }
// #warning Not implemented: TypeChecker::checkBinaryExp
  return PrimitiveType::Int;
}

TypePtr TypeChecker::checkFuncFParam(AST::FuncFParamPtr node){
  TypePtr base_type = node->btype == BasicType::Int ? PrimitiveType::Int : PrimitiveType::Void;
  if(!node->is_array){
    return base_type;
  }
  std::vector<int> dims;
  // 数组形参第一维可以未定
  dims.push_back(-1);
  if(node->array_dims){
    dims.insert(dims.end(), node->array_dims->begin(), node->array_dims->end());
  }
  return ArrayType::create(base_type, dims);
}

TypePtr TypeChecker::checkFuncFParams(AST::FuncFParamsPtr node){
  for(auto& p : node->params){
    auto param_type = symbol_table.add_symbol(p->ident, check(p));
    if(!param_type){
      throw CompileError(ErrorCode::Redefinition, "Redefinition of parameter '" + p->ident + "' at line " + std::to_string(p->lineno));
    }
    p->symbol = param_type;
  }
  return nullptr;
}

TypePtr TypeChecker::checkEmptyStmt(AST::EmptyStmtPtr node){
  return nullptr;
}

TypePtr TypeChecker::checkIfStmt(AST::IfStmtPtr node){
  TypePtr cond_type = check(node->cond);
  if(!cond_type || !cond_type->compatible(PrimitiveType::Int)){
    throw CompileError(ErrorCode::IncompatibleConversion, "condition must be integer type at line " + std::to_string(node->lineno));
  }
  if(node->stmt){
    check(node->stmt);
  }
  if(node->else_stmt){
    check(node->else_stmt);
  }
  return nullptr;
}

TypePtr TypeChecker::checkWhileStmt(AST::WhileStmtPtr node){
  TypePtr cond_type = check(node->cond);
  if(!cond_type || !cond_type->compatible(PrimitiveType::Int)){
    throw CompileError(ErrorCode::IncompatibleConversion, "condition must be integer type at line " + std::to_string(node->lineno));
  }
  if(node->stmt){
    check(node->stmt);
  }
  return nullptr;
}

TypePtr TypeChecker::checkInitValList(AST::InitValListPtr node, const TypePtr& expected_type, int lineno) {
  if (!node) {
    return nullptr;
  }

  // 标量变量不允许列表初始化
  if (expected_type->compatible(PrimitiveType::Int)) {
    throw CompileError(ErrorCode::ExcessInitializers, "Excess elements in scalar initializer at line " + std::to_string(lineno));
  }

  auto arr = std::dynamic_pointer_cast<ArrayType>(expected_type);
  if (!arr) {
    throw CompileError(ErrorCode::InvalidInitializer, "invalid initializer at line " + std::to_string(lineno));
  }
  size_t arr_size = 1;
  for(size_t i = 0; i < arr->dims.size(); ++i){
    ASSERT(arr->dims[i] > 0, "array dimension must be positive");
    arr_size *= static_cast<size_t>(arr->dims[i]);
  }
  // size_t cap = total_elems(arr->dims, 0);
  size_t filled = 0;
  check_array_init_list(node, arr->dims, 0, arr_size, filled);

  if (filled > arr_size) {
    throw CompileError(ErrorCode::ExcessInitializers, "excess elements in array initializer at line " + std::to_string(lineno));
  }

  return nullptr;
}

TypeChecker::SubarrayChoice TypeChecker::pick_subarray_block(size_t filled, const std::vector<int>& dims, size_t dim_begin) const {
  // 从当前层级+1的子数组开始
  for(size_t i = dim_begin + 1; i < dims.size(); ++i){
    size_t subarr_size = 1;
    for(size_t j = i; j < dims.size(); ++j){
      ASSERT(dims[j] > 0, "Array dimension must be positive");
      subarr_size *= (dims[j]);
    }
    if(filled % subarr_size == 0){
      // 返回可填充的层级和填充的子数组大小
      return {i, subarr_size};
    }
  }
  return {dims.size(), 0};
}

// 当前处理节点，原数组维度信息，开始填充的层级，子数组大小
void TypeChecker::check_array_init_list(AST::NodePtr init_node, const std::vector<int>& dims, size_t dim_begin, size_t block_size, size_t& filled){
  ASSERT(dim_begin <= dims.size(), "dimension out of range");
  // 只有一个单层空列表
  if(!init_node){
    filled += block_size;
    return;
  }

  auto list = std::dynamic_pointer_cast<AST::InitValList>(init_node);
  if(!list){
    throw CompileError(ErrorCode::InvalidInitializer, "Array initializer must be an initializer list(line " + std::to_string(init_node->lineno) + ")");
  }

  size_t block_begin = filled;
  size_t block_end = block_begin + block_size;
  for(auto& val : list->vals){
    if(filled >= block_end){
      throw CompileError(ErrorCode::ExcessInitializers, "Excess elements in array initializer");
    }

    // 子列表
    if(auto sub_list = std::dynamic_pointer_cast<AST::InitValList>(val)){
      size_t local_filled = filled - block_begin; //当前层已填充的位置
      auto choice = pick_subarray_block(local_filled, dims, dim_begin);
      size_t sub_block = choice.block_size;
      // 没有可供子列表填充的子数组，报错
      if(choice.block_size == 0){
        throw CompileError(ErrorCode::ExcessInitializers, "Excess elements in array initializer");
      }
      // 递归处理
      check_array_init_list(sub_list, dims, choice.dim_index, sub_block, filled);
      continue;
    }

    // 空列表{}
    if(!val){
      size_t local_filled = filled - block_begin;
      auto choice = pick_subarray_block(local_filled, dims, dim_begin);
      if(choice.block_size == 0){
        throw CompileError(ErrorCode::ExcessInitializers, "Excess elements in array initializer");
      }
      filled += choice.block_size;
      continue;
    }

    // 单个标量，检查类型后填充
    TypePtr scalar_type = check(val);
    if(!scalar_type || !scalar_type->compatible(PrimitiveType::Int)){
      throw CompileError(ErrorCode::IncompatibleConversion, "Initializer scalar for array must be int type");
    }
    filled += 1;
  }
  // 剩下的填0
  filled = block_end;
}
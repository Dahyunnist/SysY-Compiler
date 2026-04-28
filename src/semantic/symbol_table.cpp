#include "symbol_table.hpp"

SymbolPtr SymbolTable::add_symbol(std::string name, TypePtr type) {
  // 实现符号表的插入操作
  // 并设置 symbol 的 unique_name 属性（你也可以等到 IR Translation 阶段再设置）
  // 对于局部变量和数组，最好为该标识符重新生成一个唯一名称
  // 对于全局变量和函数，直接使用原名称即可
  // 最后，如果插入成功，返回新的符号
  // 如果符号已经存在，返回 nullptr

// #warning Not implemented: SymbolTable::add_symbol
  if(find_symbol(name, true) != nullptr){
    return nullptr;
  }
  auto symbol = Symbol::create(name, type);
  symbol->scope_depth = scope_depth;
  symbol->scope_id = current_scope_id;
  symbol->is_global = (scope_depth == 0);

  if(symbol->is_global){
    symbol->unique_name = name;
  }
  else{
    symbol->unique_name = name + "@" + std::to_string(scope_depth) + "_" + std::to_string(symbol->scope_id);
  }

  new_symbols.push_back(name);
  // symbol_tbl[name].push_back(SCOPE);
  symbol_tbl[name].push_back(symbol);

  return symbol;
}

SymbolPtr SymbolTable::find_symbol(std::string name,
                                   bool in_current_scope) const {
  // 实现符号表的查找操作
  // 找到了返回对应的符号，否则返回 nullptr
  // in_current_scope 为 true 时，只在当前作用域查找
  auto it = symbol_tbl.find(name);
  if(it == symbol_tbl.end() || it->second.empty()){
    return nullptr;
  }
  SymbolPtr symbol = it->second.back();
  if(!in_current_scope){
    return symbol;
  }
  else if(symbol->scope_id == current_scope_id){
      return symbol;
  }

// #warning Not implemented: SymbolTable::find_symbol
  return nullptr;
}

void SymbolTable::enter_scope() {
  // 实现符号表的进入作用域操作
  // 需要创建一个新的作用域
  scope_depth++;
  current_scope_id = ++next_scope_id;
  scope_ids.push_back(current_scope_id);
  new_symbols.push_back("0SCOPE");
// #warning Not implemented: SymbolTable::enter_scope
}

void SymbolTable::exit_scope() {
  // 实现符号表的退出作用域操作
  // 需要删除当前作用域中的所有符号
  ASSERT(scope_depth > 0, "now in global scope, cannot leave scope");
  while(!new_symbols.empty() && new_symbols.back() != "0SCOPE"){
    auto symbol_name = new_symbols.back();
    auto it = symbol_tbl.find(symbol_name);
    if(it != symbol_tbl.end() && !it->second.empty()){
      it->second.pop_back();
      if(it->second.empty()){
        symbol_tbl.erase(it);
      }
    }
    new_symbols.pop_back();
  }
  if(!new_symbols.empty()){
      new_symbols.pop_back();
  }
  scope_ids.pop_back();
  current_scope_id = scope_ids.back();
  scope_depth--;
// #warning Not implemented: SymbolTable::exit_scope
}
#pragma once

#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include "parser.h"

struct Symbol {
    std::string name;
    int addr = 0;                 // 静态内存首地址
    bool is_array = false;
    int size = 1;                 // 普通 int 为 1，数组为元素个数

    bool is_func = false;
    std::string label;            // 函数入口标签
    std::vector<int> param_addrs; // 函数形参的静态地址列表
};

class CodeGen {
public:
    bool generate(const ASTNode& root, std::vector<std::string>& outAsm);

private:
    std::vector<std::string> out;
    std::vector<std::unordered_map<std::string, Symbol>> scopes;

    int next_addr = 0x1000;
    int label_id = 0;
    bool has_error = false;
    std::string current_func_end;

    // 乘除法内置子程序保留地址与标志
    bool need_mul = false;
    bool need_div = false;
    int mul_a_addr = 0, mul_b_addr = 0;
    int div_a_addr = 0, div_b_addr = 0;

    // 基础发射与报错工具
    void emit(const std::string& inst);
    void error(const std::string& file, const std::string& msg);
    std::string newLabel(const std::string& prefix = "__L");
    int allocMem(int words, const std::string& file);

    // 作用域与符号表
    void enterScope();
    void exitScope(int saved_addr);
    bool declareSymbol(const Symbol& sym, const std::string& file);
    Symbol* lookupSymbol(const std::string& name);

    // 硬件栈操作辅助 (R13)
    void pushReg(int reg);
    void popReg(int reg);

    // AST 遍历
    void genProgram(const ASTNode& root);
    void genVarDecl(const ASTNode& node, bool is_global);
    void genFunction(const ASTNode& node);
    void genStmt(const ASTNode& node);
    void genAssign(const ASTNode& node);
    void genIf(const ASTNode& node);
    void genWhile(const ASTNode& node);
    void genReturn(const ASTNode& node);

    // 表达式与函数调用
    void genExpr(const ASTNode& node, int reg);
    void genCall(const ASTNode& node, int reg);
    void genBinaryOp(const ASTNode& node, int reg);
    void genUnaryOp(const ASTNode& node, int reg);

    // 内置软件乘除子程序
    void emitBuiltinMath();
};
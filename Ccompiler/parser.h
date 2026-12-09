#pragma "once"

#include <iostream>
#include <vector>

#include "lexer.h"

enum class NodeType {
    Program,    // 整个文件（根节点）
    Function,   // 函数定义
    VarDecl,    // 变量声明
    Assign,     // 赋值语句
    If,         // 条件分支
    While,      // 循环语句
    Else,
    Return,     // 返回语句
    Call,       // 函数调用
    BinaryOp,   // 双目运算 a + b
    UnaryOp,    // 单目运算 !a
    Number,     // 数字常量
    Variable    // 变量引用
};

struct ASTNode {
    NodeType type;
    std::string name;               // 存变量名、函数名（如 "main"）
    int value = 0;                  // 存数字字面量的值（如 10, 0x8000）
    tokenFormat op = tokenFormat::t_eof; // 存运算符类型（如 t_add, t_eq）
    tokenFormat returnType = tokenFormat::t_int; // 可选：存 int 或 void

    // 统一用 vector 存所有子节点，按约定下标取用即可
    std::vector<ASTNode> params;
    std::vector<ASTNode> children;

    // debug purpose
    std::string fromFile;
};

struct Result {
    ASTNode node;
    bool error;
};

int parse(std::vector<Token> * tokens, int start, int end, ASTNode* node);
void printAST(const ASTNode& node, int depth = 0) ;
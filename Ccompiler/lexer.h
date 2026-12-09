#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "load.h"

enum class tokenFormat {
    // Keyword
    t_void,
    t_int,
    t_if,
    t_else,
    t_while,
    t_return,

    // Identifier & Literal
    t_identifier,
    t_number,

    // Operator (算术、位运算、指针/取址)
    t_add,      // +
    t_sub,      // -
    t_mul,      // * (乘号 / 指针解引用)
    t_div,      // /
    t_and,      // & (按位与 / 取地址)
    t_or,       // |
    t_xor,      // ^
    t_not,      // ~
    t_shl,      // <<
    t_shr,      // >>

    // Operator (赋值与比较)
    t_assign,   // =
    t_eq,       // ==
    t_neq,      // !=
    t_lt,       // <
    t_gt,       // >
    t_lte,      // <=
    t_gte,      // >=
    t_orcmp,    // ||
    t_andcmp,   // &&
    t_addassign,// +=
    t_subassign,// -=
    t_mulassign,// *=
    t_divassign,// /=
    t_inc,      // ++
    t_dec,      // --

    // Delimiter
    t_semi,     // ;
    t_comma,    // ,
    t_lparen,   // (
    t_rparen,   // )
    t_lbrace,   // {
    t_rbrace,   // }
    t_lbracket, // [
    t_rbracket, // ]

    // EOF
    t_eof
};

struct Token {
    tokenFormat type;
    std::string str;
    int value;

    size_t line;
    size_t col;  // 原来写的 row，改成 col（列号）更不易和 line 混淆
    std::string file;
};

// 固定字符串到 Token 类型的映射表（关键字 + 运算符 + 分隔符）
const std::unordered_map<std::string, tokenFormat> TOKEN_TABLE = {
    // Keywords
    {"void",   tokenFormat::t_void},
    {"int",    tokenFormat::t_int},
    {"if",     tokenFormat::t_if},
    {"else",   tokenFormat::t_else},
    {"while",  tokenFormat::t_while},
    {"return", tokenFormat::t_return},

    // Operators
    {"+",  tokenFormat::t_add},
    {"-",  tokenFormat::t_sub},
    {"*",  tokenFormat::t_mul},
    {"/",  tokenFormat::t_div},
    {"&",  tokenFormat::t_and},
    {"|",  tokenFormat::t_or},
    {"^",  tokenFormat::t_xor},
    {"~",  tokenFormat::t_not},
    {"<<", tokenFormat::t_shl},
    {">>", tokenFormat::t_shr},
    {"=",  tokenFormat::t_assign},
    {"==", tokenFormat::t_eq},
    {"!=", tokenFormat::t_neq},
    {"<",  tokenFormat::t_lt},
    {">",  tokenFormat::t_gt},
    {"<=", tokenFormat::t_lte},
    {">=", tokenFormat::t_gte},
    {"||", tokenFormat::t_orcmp},
    {"&&", tokenFormat::t_andcmp},
    {"+=", tokenFormat::t_addassign},
    {"-=", tokenFormat::t_subassign},
    {"*=", tokenFormat::t_mulassign},
    {"/=", tokenFormat::t_divassign},
    {"++", tokenFormat::t_inc},
    {"--", tokenFormat::t_dec},

    // Delimiters
    {";", tokenFormat::t_semi},
    {",", tokenFormat::t_comma},
    {"(", tokenFormat::t_lparen},
    {")", tokenFormat::t_rparen},
    {"{", tokenFormat::t_lbrace},
    {"}", tokenFormat::t_rbrace},
    {"[", tokenFormat::t_lbracket},
    {"]", tokenFormat::t_rbracket}
};

int lex(file* files, std::vector<Token>* token);
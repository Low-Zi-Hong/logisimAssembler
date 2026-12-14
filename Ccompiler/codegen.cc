#include "codegen.h"

void CodeGen::emit(const std::string& inst) {
    out.push_back(inst);
}

void CodeGen::error(const std::string& file, const std::string& msg) {
    std::cerr << (file.empty() ? "codegen" : file) << ": error: " << msg << "\n";
    has_error = true;
}

std::string CodeGen::newLabel(const std::string& prefix) {
    return prefix + "_" + std::to_string(label_id++);
}

int CodeGen::allocMem(int words, const std::string& file) {
    if (next_addr + words > 0x7000) {
        error(file, "Static memory overflow (exceeded 0x6FFF limit)");
        return 0x1000;
    }
    int addr = next_addr;
    next_addr += words;
    return addr;
}

void CodeGen::enterScope() {
    scopes.emplace_back();
}

void CodeGen::exitScope(int saved_addr) {
    if (!scopes.empty()) {
        scopes.pop_back();
    }
    next_addr = saved_addr;
}

bool CodeGen::declareSymbol(const Symbol& sym, const std::string& file) {
    if (scopes.empty()) enterScope();
    auto& current = scopes.back();
    if (current.find(sym.name) != current.end()) {
        error(file, "Redeclaration of symbol '" + sym.name + "'");
        return false;
    }
    current[sym.name] = sym;
    return true;
}

Symbol* CodeGen::lookupSymbol(const std::string& name) {
    for (int i = (int)scopes.size() - 1; i >= 0; --i) {
        auto it = scopes[i].find(name);
        if (it != scopes[i].end()) {
            return &it->second;
        }
    }
    return nullptr;
}

void CodeGen::pushReg(int reg) {
    emit("LDI R14, 1");
    emit("SUB R13, R14, R13");
    emit("STRR R" + std::to_string(reg) + ", R13");
}

void CodeGen::popReg(int reg) {
    emit("LODR R" + std::to_string(reg) + ", R13");
    emit("LDI R14, 1");
    emit("ADD R13, R14, R13");
}

bool CodeGen::generate(const ASTNode& root, std::vector<std::string>& outAsm) {
    out.clear();
    scopes.clear();
    next_addr = 0x1000;
    label_id = 0;
    has_error = false;
    need_mul = false;
    need_div = false;

    genProgram(root);

    if (has_error) return false;
    outAsm = out;
    return true;
}

void CodeGen::genProgram(const ASTNode& root) {
    enterScope(); // 全局作用域 scopes[0]

    // 为软件乘除预留 4 个静态传递地址（仅在程序用到 * 或 / 时才会生成子程序）
    mul_a_addr = allocMem(1, "builtin");
    mul_b_addr = allocMem(1, "builtin");
    div_a_addr = allocMem(1, "builtin");
    div_b_addr = allocMem(1, "builtin");

    // 1. 开机引导头
    emit("NOP");
    emit("NOP");
    emit("LDI R0, 0");
    emit("LDI R13, 0x7FFF");

    // 2. 第一趟：分配并初始化所有全局变量
    for (const auto& child : root.children) {
        if (child.type == NodeType::VarDecl) {
            genVarDecl(child, true);
        }
    }

    // 3. 跳转进入 main 并在返回后停机
    emit("LDI R15, __program_end");
    emit("JMP main");
    emit("__program_end:");
    emit("HLT");
    emit("halt_trap:");
    emit("JMP halt_trap");

    // 4. 第二趟：生成所有自定义函数
    for (const auto& child : root.children) {
        if (child.type == NodeType::Function) {
            genFunction(child);
        }
    }

    // 5. 若有用到变量乘除，追加内置软件乘除子程序
    emitBuiltinMath();

    if (!lookupSymbol("main")) {
        error(root.fromFile, "Undefined reference to 'main'");
    }
}

void CodeGen::genVarDecl(const ASTNode& node, bool is_global) {
    bool is_arr = (node.value > 0);
    int count = is_arr ? node.value : 1;
    int base = allocMem(count, node.fromFile);

    Symbol sym;
    sym.name = node.name;
    sym.addr = base;
    sym.is_array = is_arr;
    sym.size = count;
    if (!declareSymbol(sym, node.fromFile)) return;

    // 写入初始值（若有）
    for (int i = 0; i < (int)node.children.size() && i < count; ++i) {
        genExpr(node.children[i], 1);
        emit("STR R1, R0, " + std::to_string(base + i));
    }
}

void CodeGen::genFunction(const ASTNode& node) {
    Symbol funcSym;
    funcSym.name = node.name;
    funcSym.is_func = true;
    funcSym.label = node.name;

    // 为形参分配固定静态地址（全局生命周期，不随块回收）
    for (const auto& param : node.params) {
        int pAddr = allocMem(1, param.fromFile);
        funcSym.param_addrs.push_back(pAddr);
    }

    if (!declareSymbol(funcSym, node.fromFile)) return;

    emit(funcSym.label + ":");
    pushReg(15); // Prologue: 保存返回地址 LR

    int saved_addr = next_addr;
    enterScope();

    // 在函数局部作用域登记形参名称
    for (int i = 0; i < (int)node.params.size(); ++i) {
        Symbol pSym;
        pSym.name = node.params[i].name;
        pSym.addr = funcSym.param_addrs[i];
        pSym.is_array = false;
        pSym.size = 1;
        declareSymbol(pSym, node.params[i].fromFile);
    }

    current_func_end = newLabel("__func_end_" + node.name);

    for (const auto& stmt : node.children) {
        genStmt(stmt);
    }

    // Epilogue: 统一出口，恢复返回地址并跳回
    emit(current_func_end + ":");
    popReg(15);
    emit("JMPR R15");

    exitScope(saved_addr);
}

void CodeGen::genStmt(const ASTNode& node) {
    if (has_error) return;

    switch (node.type) {
        case NodeType::VarDecl:
            genVarDecl(node, false);
            break;
        case NodeType::Assign:
            genAssign(node);
            break;
        case NodeType::If:
            genIf(node);
            break;
        case NodeType::While:
            genWhile(node);
            break;
        case NodeType::Return:
            genReturn(node);
            break;
        case NodeType::Call:
            genCall(node, 1);
            break;
        default:
            error(node.fromFile, "Unsupported statement node in codegen");
            break;
    }
}

void CodeGen::genAssign(const ASTNode& node) {
    Symbol* sym = lookupSymbol(node.name);
    if (!sym || sym->is_func) {
        error(node.fromFile, "Undefined variable '" + node.name + "'");
        return;
    }

    if (node.children.size() == 1) {
        // 普通变量赋值：x = val / x++ / x += val
        genExpr(node.children[0], 1);
        emit("STR R1, R0, " + std::to_string(sym->addr));
    } else if (node.children.size() == 2) {
        // 数组元素赋值：arr[idx] = val
        genExpr(node.children[0], 1); // 下标算进 R1
        genExpr(node.children[1], 2); // 右值算进 R2（保护 R1）
        emit("LDI R14, " + std::to_string(sym->addr));
        emit("ADD R14, R1, R14");
        emit("STRR R2, R14");
    } else {
        error(node.fromFile, "Invalid assignment node for '" + node.name + "'");
    }
}

void CodeGen::genIf(const ASTNode& node) {
    if (node.params.empty()) {
        error(node.fromFile, "Missing condition in 'if'");
        return;
    }

    std::string elseLabel = newLabel("__if_else");
    std::string endLabel = newLabel("__if_end");

    // 条件表达式在 params[0]
    genExpr(node.params[0], 1);
    emit("SUB R1, R0, R14");
    emit("BEQ " + elseLabel);

    // children[0 .. bodyEnd-1] 全是 if 块内语句
    bool hasElse = (!node.children.empty() && node.children.back().type == NodeType::Else);
    int bodyEnd = hasElse ? (int)node.children.size() - 1 : (int)node.children.size();

    int saved_addr = next_addr;
    enterScope();
    for (int i = 0; i < bodyEnd; ++i) {
        genStmt(node.children[i]);
    }
    exitScope(saved_addr);

    if (hasElse) {
        emit("JMP " + endLabel);
        emit(elseLabel + ":");

        const ASTNode& elseNode = node.children.back();
        int else_saved = next_addr;
        enterScope();
        for (const auto& stmt : elseNode.children) {
            genStmt(stmt);
        }
        exitScope(else_saved);

        emit(endLabel + ":");
    } else {
        emit(elseLabel + ":");
    }
}

void CodeGen::genWhile(const ASTNode& node) {
    if (node.params.empty()) {
        error(node.fromFile, "Missing condition in 'while'");
        return;
    }

    std::string startLabel = newLabel("__while_start");
    std::string endLabel = newLabel("__while_end");

    emit(startLabel + ":");
    // 条件表达式在 params[0]
    genExpr(node.params[0], 1);
    emit("SUB R1, R0, R14");
    emit("BEQ " + endLabel);

    // children[0 .. size-1] 全是 while 循环体语句
    int saved_addr = next_addr;
    enterScope();
    for (int i = 0; i < (int)node.children.size(); ++i) {
        genStmt(node.children[i]);
    }
    exitScope(saved_addr);

    emit("JMP " + startLabel);
    emit(endLabel + ":");
}
void CodeGen::genReturn(const ASTNode& node) {
    if (!node.children.empty()) {
        genExpr(node.children[0], 1); // 返回值放入 R1
    }
    emit("JMP " + current_func_end);
}

void CodeGen::genExpr(const ASTNode& node, int reg) {
    if (has_error) return;
    if (reg > 12) {
        error(node.fromFile, "Expression too complex (exceeded 12 register depth)");
        return;
    }

    switch (node.type) {
        case NodeType::Number:
            emit("LDI R" + std::to_string(reg) + ", " + std::to_string(node.value));
            break;

        case NodeType::Variable: {
            Symbol* sym = lookupSymbol(node.name);
            if (!sym || sym->is_func) {
                error(node.fromFile, "Undefined variable '" + node.name + "'");
                return;
            }
            if (node.children.empty()) {
                if (sym->is_array) {
                    // 数组名作右值时退化为首地址
                    emit("LDI R" + std::to_string(reg) + ", " + std::to_string(sym->addr));
                } else {
                    emit("LOD R" + std::to_string(reg) + ", " + std::to_string(sym->addr));
                }
            } else {
                // 数组下标读取 arr[i]
                genExpr(node.children[0], reg);
                emit("LDI R14, " + std::to_string(sym->addr));
                emit("ADD R14, R" + std::to_string(reg) + ", R14");
                emit("LODR R" + std::to_string(reg) + ", R14");
            }
            break;
        }

        case NodeType::Call:
            genCall(node, reg);
            break;

        case NodeType::BinaryOp:
            genBinaryOp(node, reg);
            break;

        case NodeType::UnaryOp:
            genUnaryOp(node, reg);
            break;

        default:
            error(node.fromFile, "Invalid expression node (type=" +
                    std::to_string((int)node.type) + ", name='" + node.name + "')");
                break;
    }
}

void CodeGen::genCall(const ASTNode& node, int reg) {
    // 1. 拦截内置硬件外设指令
    if (node.name == "clear") {
        emit("CLR");
        return;
    }
    if (node.name == "cleark") {
        emit("CLRK");
        return;
    }
    if (node.name == "readkey" || node.name == "read") {
        emit("READ R" + std::to_string(reg));
        return;
    }
    if (node.name == "draw") {
        if (node.children.size() != 2) {
            error(node.fromFile, "draw() expects 2 arguments (yx, color)");
            return;
        }
        if (reg + 1 > 12) {
            error(node.fromFile, "Register overflow in draw()");
            return;
        }
        genExpr(node.children[0], reg);
        genExpr(node.children[1], reg + 1);
        emit("DRWR R" + std::to_string(reg) + ", R" + std::to_string(reg + 1));
        return;
    }

    // 2. 自定义函数调用
    Symbol* func = lookupSymbol(node.name);
    if (!func || !func->is_func) {
        error(node.fromFile, "Call to undefined function '" + node.name + "'");
        return;
    }
    if (node.children.size() != func->param_addrs.size()) {
        error(node.fromFile, "Argument count mismatch when calling '" + node.name + "'");
        return;
    }

    // Caller-saved: 保护当前活跃的 R1 ~ reg-1
    for (int r = 1; r < reg; ++r) {
        pushReg(r);
    }

    // 计算实参并写入目标形参的静态地址
    for (int i = 0; i < (int)node.children.size(); ++i) {
        genExpr(node.children[i], 1);
        emit("STR R1, R0, " + std::to_string(func->param_addrs[i]));
    }

    std::string retLabel = newLabel("__ret_" + node.name);
    emit("LDI R15, " + retLabel);
    emit("JMP " + func->label);
    emit(retLabel + ":");

    // 若调用点在表达式内部（reg > 1），先把 R1 的返回值搬到目标寄存器
    if (reg != 1) {
        emit("ADD R1, R0, R" + std::to_string(reg));
    }

    // 逆序恢复之前保护的寄存器
    for (int r = reg - 1; r >= 1; --r) {
        popReg(r);
    }
}

void CodeGen::genUnaryOp(const ASTNode& node, int reg) {
    const ASTNode& operand = node.children[0];
    std::string rStr = "R" + std::to_string(reg);

    if (node.op == tokenFormat::t_sub) {
        genExpr(operand, reg);
        emit("SUB R0, " + rStr + ", " + rStr);
    } else if (node.op == tokenFormat::t_not) {
        // lexer.h 中 t_not 对应按位取反 '~'
        genExpr(operand, reg);
        emit("NOT " + rStr + ", " + rStr);
    } else if (node.op == tokenFormat::t_and) {
        // 取地址 &var
        if (operand.type != NodeType::Variable) {
            error(node.fromFile, "Address-of '&' requires a variable");
            return;
        }
        Symbol* sym = lookupSymbol(operand.name);
        if (!sym) {
            error(node.fromFile, "Undefined variable '" + operand.name + "'");
            return;
        }
        emit("LDI " + rStr + ", " + std::to_string(sym->addr));
        if (!operand.children.empty()) {
            // &arr[i]
            genExpr(operand.children[0], reg + 1);
            emit("ADD " + rStr + ", R" + std::to_string(reg + 1) + ", " + rStr);
        }
    } else if (node.op == tokenFormat::t_mul) {
        // 指针解引用 *ptr
        genExpr(operand, reg);
        emit("LODR " + rStr + ", " + rStr);
    } else {
        error(node.fromFile, "Unsupported unary operator");
    }
}

void CodeGen::genBinaryOp(const ASTNode& node, int reg) {
    const ASTNode& lhs = node.children[0];
    const ASTNode& rhs = node.children[1];
    std::string rA = "R" + std::to_string(reg);
    std::string rB = "R" + std::to_string(reg + 1);

    // 1. 短路逻辑运算 && (t_andcmp) 和 || (t_orcmp)
    if (node.op == tokenFormat::t_andcmp) {
        std::string lFalse = newLabel("__land_false");
        std::string lEnd = newLabel("__land_end");
        genExpr(lhs, reg);
        emit("SUB " + rA + ", R0, R14");
        emit("BEQ " + lFalse);
        genExpr(rhs, reg);
        emit("SUB " + rA + ", R0, R14");
        emit("BEQ " + lFalse);
        emit("LDI " + rA + ", 1");
        emit("JMP " + lEnd);
        emit(lFalse + ":");
        emit("LDI " + rA + ", 0");
        emit(lEnd + ":");
        return;
    }

    if (node.op == tokenFormat::t_orcmp) {
        std::string lTrue = newLabel("__lor_true");
        std::string lEnd = newLabel("__lor_end");
        genExpr(lhs, reg);
        emit("SUB " + rA + ", R0, R14");
        emit("BNE " + lTrue);
        genExpr(rhs, reg);
        emit("SUB " + rA + ", R0, R14");
        emit("BNE " + lTrue);
        emit("LDI " + rA + ", 0");
        emit("JMP " + lEnd);
        emit(lTrue + ":");
        emit("LDI " + rA + ", 1");
        emit(lEnd + ":");
        return;
    }

    // 2. 乘除法常量 2^n 移位快速路径
    if ((node.op == tokenFormat::t_mul || node.op == tokenFormat::t_div) &&
        rhs.type == NodeType::Number && rhs.value > 0 && (rhs.value & (rhs.value - 1)) == 0) {
        int shift = 0;
        int v = rhs.value;
        while (v > 1) { v >>= 1; shift++; }
        genExpr(lhs, reg);
        if (shift > 0) {
            emit("LDI R14, " + std::to_string(shift));
            if (node.op == tokenFormat::t_mul) {
                emit("SAL " + rA + ", R14, " + rA);
            } else {
                emit("SAR " + rA + ", R14, " + rA);
            }
        }
        return;
    }

    // 3. 通用变量乘除法 -> 调用内置软件子程序
    if (node.op == tokenFormat::t_mul || node.op == tokenFormat::t_div) {
        for (int r = 1; r < reg; ++r) pushReg(r);

        genExpr(lhs, 1);
        emit("STR R1, R0, " + std::to_string(node.op == tokenFormat::t_mul ? mul_a_addr : div_a_addr));
        genExpr(rhs, 1);
        emit("STR R1, R0, " + std::to_string(node.op == tokenFormat::t_mul ? mul_b_addr : div_b_addr));

        std::string retL = newLabel("__math_ret");
        emit("LDI R15, " + retL);
        if (node.op == tokenFormat::t_mul) {
            need_mul = true;
            emit("JMP __builtin_mul");
        } else {
            need_div = true;
            emit("JMP __builtin_div");
        }
        emit(retL + ":");

        if (reg != 1) emit("ADD R1, R0, " + rA);
        for (int r = reg - 1; r >= 1; --r) popReg(r);
        return;
    }

    // 4. 常规双目运算：先算左进 reg，再算右进 reg+1
    genExpr(lhs, reg);
    genExpr(rhs, reg + 1);

    switch (node.op) {
        case tokenFormat::t_add:
            emit("ADD " + rA + ", " + rB + ", " + rA);
            break;
        case tokenFormat::t_sub:
            emit("SUB " + rA + ", " + rB + ", " + rA);
            break;
        case tokenFormat::t_or:
            emit("OR " + rA + ", " + rB + ", " + rA);
            break;
        case tokenFormat::t_xor:
            emit("XOR " + rA + ", " + rB + ", " + rA);
            break;
        case tokenFormat::t_shl:
            emit("SAL " + rA + ", " + rB + ", " + rA);
            break;
        case tokenFormat::t_shr:
            emit("SAR " + rA + ", " + rB + ", " + rA);
            break;
        case tokenFormat::t_and:
            // 德摩根定律展开: A & B = ~((~A) | (~B))
            emit("NOT " + rA + ", " + rA);
            emit("NOT " + rB + ", " + rB);
            emit("OR " + rA + ", " + rB + ", " + rA);
            emit("NOT " + rA + ", " + rA);
            break;

        // 关系比较（统一输出 1 或 0 到 rA）
        case tokenFormat::t_eq:
        case tokenFormat::t_neq:
        case tokenFormat::t_lt:
        case tokenFormat::t_gt:
        case tokenFormat::t_lte:
        case tokenFormat::t_gte: {
            std::string lTrue = newLabel("__cmp_true");
            std::string lEnd = newLabel("__cmp_end");

            if (node.op == tokenFormat::t_eq) {
                emit("SUB " + rA + ", " + rB + ", R14");
                emit("BEQ " + lTrue);
            } else if (node.op == tokenFormat::t_neq) {
                emit("SUB " + rA + ", " + rB + ", R14");
                emit("BNE " + lTrue);
            } else if (node.op == tokenFormat::t_lt) {
                emit("SUB " + rA + ", " + rB + ", R14");
                emit("BLT " + lTrue);
            } else if (node.op == tokenFormat::t_gt) {
                emit("SUB " + rB + ", " + rA + ", R14"); // 对调转为 b < a
                emit("BLT " + lTrue);
            } else if (node.op == tokenFormat::t_lte) {
                // a <= b 等价于 !(b < a)
                std::string lFalse = newLabel("__cmp_false");
                emit("SUB " + rB + ", " + rA + ", R14");
                emit("BLT " + lFalse);
                emit("LDI " + rA + ", 1");
                emit("JMP " + lEnd);
                emit(lFalse + ":");
                emit("LDI " + rA + ", 0");
                emit(lEnd + ":");
                return;
            } else if (node.op == tokenFormat::t_gte) {
                // a >= b 等价于 !(a < b)
                std::string lFalse = newLabel("__cmp_false");
                emit("SUB " + rA + ", " + rB + ", R14");
                emit("BLT " + lFalse);
                emit("LDI " + rA + ", 1");
                emit("JMP " + lEnd);
                emit(lFalse + ":");
                emit("LDI " + rA + ", 0");
                emit(lEnd + ":");
                return;
            }

            emit("LDI " + rA + ", 0");
            emit("JMP " + lEnd);
            emit(lTrue + ":");
            emit("LDI " + rA + ", 1");
            emit(lEnd + ":");
            break;
        }

        default:
            error(node.fromFile, "Unsupported binary operator");
            break;
    }
}

void CodeGen::emitBuiltinMath() {
    // 16-bit 无符号/低位软件乘法 (R1 = A * B)
    if (need_mul) {
        emit("__builtin_mul:");
        emit("LOD R2, " + std::to_string(mul_a_addr)); // 被乘数 A
        emit("LOD R3, " + std::to_string(mul_b_addr)); // 乘数 B
        emit("LDI R1, 0");                             // 结果累加器
        emit("LDI R4, 1");                             // 掩码 1
        emit("LDI R5, 16");                            // 循环 16 次
        emit("__mul_loop:");
        emit("SUB R5, R0, R14");
        emit("BEQ __mul_done");
        // 测试 R3 最低位 (R3 & 1)
        emit("NOT R3, R6");
        emit("NOT R4, R7");
        emit("OR R6, R7, R6");
        emit("NOT R6, R6");
        emit("SUB R6, R0, R14");
        emit("BEQ __mul_skip");
        emit("ADD R1, R2, R1");
        emit("__mul_skip:");
        emit("SAL R2, R4, R2");
        emit("SAR R3, R4, R3");
        emit("SUB R5, R4, R5");
        emit("JMP __mul_loop");
        emit("__mul_done:");
        emit("JMPR R15");
    }

    // 16-bit 无符号恢复余数软件除法 (R1 = A / B)
    if (need_div) {
        emit("__builtin_div:");
        emit("LOD R2, " + std::to_string(div_a_addr)); // 被除数 A
        emit("LOD R3, " + std::to_string(div_b_addr)); // 除数 B
        emit("LDI R1, 0");                             // 商
        emit("SUB R3, R0, R14");
        emit("BEQ __div_done");                        // 除数为 0 直接返回 0
        emit("LDI R4, 0");                             // 余数
        emit("LDI R5, 1");                             // 常量 1
        emit("LDI R6, 15");                            // 移位偏移 15 -> 0
        emit("__div_loop:");
        emit("BLT __div_done");                        // R6 < 0 结束
        emit("SAL R4, R5, R4");
        emit("SAR R2, R6, R7");
        // 取最低位 (R7 & 1)
        emit("NOT R7, R7");
        emit("NOT R5, R8");
        emit("OR R7, R8, R7");
        emit("NOT R7, R7");
        emit("OR R4, R7, R4");
        // 若余数 R4 >= R3
        emit("SUB R4, R3, R14");
        emit("BLT __div_skip");
        emit("SUB R4, R3, R4");
        emit("SAL R5, R6, R7");
        emit("OR R1, R7, R1");
        emit("__div_skip:");
        emit("SUB R6, R5, R6");
        emit("JMP __div_loop");
        emit("__div_done:");
        emit("JMPR R15");
    }
}
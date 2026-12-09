int main() {
    // 1. 测 parseExpr: empty expression（空表达式）
    //int a = ();

    // 2. 测 parseExpr: syntax error（运算符连写）
    // int b = 1 + / 2;

    // 3. 测 parseVarDeclr: expected ';' or '='（声明漏写等号或分号）
     // int c 10;

    // 4. 测 parseVarDeclr: expected identifier（变量名非法）
    // int 123 = 5;

    // 5. 测 parse: missing ';'（行尾漏分号撞到 '}'）
    // int d = 42

    if (x+2 < 100) {
        x = 10;
    } else {
        x = 1;
    }

    if (a) {
        a = a + 1;
        b++;
    } else if (aaa) {
        asdasd();
    }

    a++;
    a+=o;

    return 0;
}

// 6. 测 parse: invalid parameter（函数参数格式不对）
// void bad_param(int) {}

// 7. 测 parse: expected '{'（函数头后面漏大括号）
// void no_brace() return;
// Tiny-C 词法分析器全功能压力测试 (test.c)
void DRAW_DOT(int yx, int color) {
    int base_addr = 0x8000;
    int target = base_addr | yx;
    return;
}

int main() {
    // 1. 十六进制与十进制数字、带数字下划线的变量名
    int pos_x1 = 0x80;
    int pos_y2 = 128;
    int color = 0x07E0;

    // 2. 紧贴无空格的算术与位运算 (+, -, *, /, <<, >>, &, |, ^, ~)
    int yx = (pos_y2<<8)|pos_x1;
    int mask = ~0x00FF ^ (1 + 2 * 3 - 4 / 2);

    // 3. 所有双字符比较与逻辑运算符 (==, !=, <=, >=, &&, ||)
    if (pos_x1 == 0x80 && pos_y2 != 0 || mask <= 100) {
        while (pos_x1 >= 0 && pos_y2 < 255) {
            pos_x1 = pos_x1 - 1;
            DRAW_DOT(yx, color);
        }
    } else {
        int arr[4];
        arr[0] = yx & mask;
    }

    return 0;
}
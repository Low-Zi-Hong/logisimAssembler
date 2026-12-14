// test.c — 编译器全链路冒烟测试
int palette[4] = {0xFFFF, 0xF800, 0x07E0, 0x001F}; // 白、红、绿、蓝

// 画一个 8x8 实心方块（测试带参函数、局部循环、位运算与 draw）
void draw_box(int x, int y, int color) {
    int dy = 0;
    while (dy < 8) {
        int y_hi = ((y + dy) & 0xFF) << 8;
        int dx = 0;
        while (dx < 8) {
            draw(y_hi | ((x + dx) & 0xFF), color);
            dx++;
        }
        dy++;
    }
    return;
}

// 坐标限幅辅助函数（测试带返回值的表达式内函数调用）
int clamp_pos(int val) {
    if (val < 0) {
        return 0;
    } else if (val > 240) {
        return 240;
    }
    return val;
}

int main() {
    int x = 120;
    int y = 120;
    int ci = 0;
    int i = 0;
    int run = 1;
    int k = 0;

    cleark();
    clear();

    // 1. 顶部画 4 色块，验证全局数组读取与初始化
    while (i < 4) {
        draw_box(16 + (i << 4), 16, palette[i]);
        i++;
    }

    // 2. 画出初始白色光标
    draw_box(x, y, palette[ci]);

    // 3. 交互主循环，验证 readkey、复合赋值与多分支
    while (run == 1) {
        k = readkey();
        if (k != 0) {
            if (k == 0x71) {          // 'q' 退出（停机到 HLT）
                run = 0;
            } else if (k == 0x20) {   // 空格清屏
                clear();
                draw_box(x, y, palette[ci]);
            } else if (k == 0x63) {   // 'c' 切换颜色
                ci++;
                if (ci == 4) {
                    ci = 0;
                }
                draw_box(x, y, palette[ci]);
            } else {
                // 擦除旧位置（画黑色 0x0000）
                draw_box(x, y, 0x0000);

                if (k == 0x77) { y -= 8; }      // 'w'
                else if (k == 0x73) { y += 8; } // 's'
                else if (k == 0x61) { x -= 8; } // 'a'
                else if (k == 0x64) { x += 8; } // 'd'

                x = clamp_pos(x);
                y = clamp_pos(y);
                draw_box(x, y, palette[ci]);
            }
        }
    }

    return 0;
}
// ===== Mini OS (Logisim C) =====
// 假设 codegen 新增内置: int readkey();  无键返回 0，读到即弹出（对应 READ）

// ---------- 全局数据 ----------
int sel = 0;
int icon_x[4] = {32, 104, 176, 32};
int icon_y[4] = {40, 40, 40, 120};
int icon_c[4] = {0xF800, 0x07E0, 0x001F, 0xFFE0};
int pal[6]    = {0xFFFF, 0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF};
int bar_c[6]  = {0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xF81F};

// 3x5 字体: 0-9 在 [0..9]，a-z 在 [10..35]，15 bit，bit14=左上
int font[36] = {
    0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39EF, 0x7292, 0x7BEF, 0x7BCE,
    0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x126A,
    0x5BAD, 0x4927, 0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x2B59, 0x6BAD, 0x388E, 0x7492,
    0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7};
int msg[7] = {0x6D, 0x69, 0x6E, 0x69, 0x20, 0x6F, 0x73};   // "mini os"

// ---------- gfx ----------
void fill_rect(int x, int y, int w, int h, int color) {
    int row = 0;
    while (row < h) {
        int yx = ((y + row) & 0xFF) << 8;
        int col = 0;
        while (col < w) {
            draw(yx | ((x + col) & 0xFF), color);
            col++;
        }
        row++;
    }
    return;
}

void frame(int x, int y, int w, int h, int t, int color) {
    fill_rect(x, y, w, t, color);               // 上
    fill_rect(x, y + h - t, w, t, color);       // 下
    fill_rect(x, y, t, h, color);               // 左
    fill_rect(x + w - t, y, t, h, color);       // 右
    return;
}

// 在 (px,py) 画一个 9x15 字符，非字母数字（含空格）不画
void draw_char(int ch, int px, int py) {
    int idx = -1;
    if (ch >= 0x30 && ch <= 0x39) {
        idx = ch - 0x30;
    } else if (ch >= 0x61 && ch <= 0x7A) {
        idx = ch - 0x61 + 10;
    }
    if (idx >= 0) {
        int g = font[idx];
        int k = 0;
        int pc = 0;
        int pr = 0;
        while (k < 15) {
            if (((g >> (14 - k)) & 1) == 1) {
                fill_rect(px + (pc << 1) + pc, py + (pr << 1) + pr, 3, 3, 0xFFFF);
            }
            pc++;
            if (pc == 3) {
                pc = 0;
                pr++;
            }
            k++;
        }
    }
    return;
}

// ---------- 桌面 ----------
void sel_frame(int i, int color) {
    frame(icon_x[i] - 4, icon_y[i] - 4, 40, 40, 2, color);
    return;
}

void draw_desktop() {
    int i = 0;
    clear();
    fill_rect(0, 240, 256, 16, 0x4208);
    fill_rect(4, 244, 8, 8, 0xC618);
    while (i < 4) {
        fill_rect(icon_x[i], icon_y[i], 32, 32, icon_c[i]);
        i++;
    }
    sel_frame(sel, 0xFFFF);
    return;
}

// 返回时 sel 即为被启动的图标
void run_desktop() {
    int run = 1;
    int k = 0;
    int nw = 0;
    draw_desktop();
    while (run == 1) {
        k = readkey();
        nw = sel;
        if (k == 0x20) {
            run = 0;
        } else if (k == 0x61) {
            if (sel > 0) { nw = sel - 1; }
        } else if (k == 0x64) {
            if (sel < 3) { nw = sel + 1; }
        } else if (k == 0x77) {
            if (sel >= 3) { nw = sel - 3; }
        } else if (k == 0x73) {
            if (sel + 3 < 4) { nw = sel + 3; }
        }
        if (nw != sel) {
            sel_frame(sel, 0x0000);
            sel = nw;
            sel_frame(sel, 0xFFFF);
        }
    }
    return;
}

// ---------- App1: 画板 ----------
void paint_cell(int cx, int cy, int col) {
    fill_rect(32 + (cx << 3), 24 + (cy << 3), 8, 8, col);
    return;
}

void paint_status(int pen, int col) {
    if (pen == 1) {
        fill_rect(240, 244, 8, 8, col);
    } else {
        fill_rect(240, 244, 8, 8, 0x0000);
    }
    return;
}

void run_paint() {
    int cx = 0;
    int cy = 0;
    int ci = 0;
    int pen = 1;
    int run = 1;
    int k = 0;
    int moved = 0;
    int col = 0xFFFF;
    clear();
    frame(28, 20, 200, 200, 2, 0x8410);
    paint_status(pen, col);
    paint_cell(cx, cy, col);
    while (run == 1) {
        k = readkey();
        moved = 0;
        if (k == 0x71) {
            run = 0;
        } else if (k == 0x20) {
            pen = pen ^ 1;
            paint_status(pen, col);
            moved = 1;                          // 变成落笔时立即落点
        } else if (k == 0x63) {
            ci++;
            if (ci == 6) { ci = 0; }
            col = pal[ci];
            paint_status(pen, col);
        } else if (k == 0x61) {
            if (cx > 0) { cx--; moved = 1; }
        } else if (k == 0x64) {
            if (cx < 23) { cx++; moved = 1; }
        } else if (k == 0x77) {
            if (cy > 0) { cy--; moved = 1; }
        } else if (k == 0x73) {
            if (cy < 23) { cy++; moved = 1; }
        }
        if (moved == 1 && pen == 1) {
            paint_cell(cx, cy, col);
        }
    }
    return;
}

// ---------- App2: 演示 ----------
void demo_keys(int key) {
    int j = 0;
    while (j < 7) {
        int col = 0x2104;
        if (((key >> (6 - j)) & 1) == 1) {
            col = 0xFFFF;
        }
        fill_rect(64 + (j << 4), 120, 12, 12, col);
        j++;
    }
    return;
}

void demo_bar(int cnt) {
    fill_rect(32, 180, 192, 12, 0x2104);
    fill_rect(32, 180, cnt, 12, 0x07E0);        // cnt=0 时宽度 0，什么都不画
    return;
}

void run_demo() {
    int i = 0;
    int run = 1;
    int k = 0;
    int key = 0;
    int cnt = 0;
    int c = 0;
    clear();
    while (i < 6) {
        c = bar_c[i];
        fill_rect(32 + (i << 5), 40, 32, 24, c);
        i++;
    }
    demo_keys(key);
    demo_bar(cnt);
    while (run == 1) {
        k = readkey();
        if (k == 0x71) {
            run = 0;
        } else if (k != 0) {
            key = k;
            cnt += 8;
            if (cnt == 200) { cnt = 0; }
            demo_keys(key);
            demo_bar(cnt);
        }
    }
    return;
}

// ---------- App3: 回显 ----------
void echo_cursor(int cx, int cy, int col) {
    int x = 2 + (cx << 3) + (cx << 2);          // 2 + cx*12
    int y = 8 + (cy << 4) + (cy << 1);          // 8 + cy*18
    fill_rect(x, y + 15, 9, 3, col);
    return;
}

void echo_erase(int cx, int cy) {
    int x = 2 + (cx << 3) + (cx << 2);
    int y = 8 + (cy << 4) + (cy << 1);
    fill_rect(x, y, 9, 15, 0x0000);
    return;
}

void echo_put(int ch, int cx, int cy) {
    int x = 2 + (cx << 3) + (cx << 2);
    int y = 8 + (cy << 4) + (cy << 1);
    draw_char(ch, x, y);
    return;
}

void run_echo() {
    int cx = 0;
    int cy = 0;
    int run = 1;
    int k = 0;
    clear();
    echo_cursor(cx, cy, 0xFFFF);
    while (run == 1) {
        k = readkey();
        if (k != 0) {
            if (k == 0x1B || k == 0x60) {       // ESC 或 ` 退出
                run = 0;
            } else {
                echo_cursor(cx, cy, 0x0000);    // 先擦光标
                if (k == 0x08) {
                    if (cx > 0) {
                        cx--;
                    } else if (cy > 0) {
                        cy--;
                        cx = 20;
                    }
                    echo_erase(cx, cy);
                } else if (k == 0x0D) {
                    cx = 0;
                    cy++;
                } else if (k >= 0x20 && k <= 0x7A) {
                    echo_put(k, cx, cy);
                    cx++;
                }
                if (cx == 21) {
                    cx = 0;
                    cy++;
                }
                if (cy == 12) {
                    clear();
                    cy = 0;
                }
                echo_cursor(cx, cy, 0xFFFF);
            }
        }
    }
    return;
}

// ---------- App4: 关于 ----------
void run_about() {
    int i = 0;
    int run = 1;
    int k = 0;
    int c = 0;
    int ch = 0;
    clear();
    frame(40, 60, 176, 120, 2, 0x07FF);
    while (i < 6) {
        c = bar_c[i];
        fill_rect(56 + (i << 5), 80, 32, 8, c);
        i++;
    }
    i = 0;
    while (i < 7) {
        ch = msg[i];
        draw_char(ch, 86 + (i << 3) + (i << 2), 120);
        i++;
    }
    while (run == 1) {
        k = readkey();
        if (k == 0x71) { run = 0; }
    }
    return;
}

// ---------- 主程序 ----------
int main() {
    int alive = 1;
    cleark();                                   // 只在启动时清一次
    while (alive == 1) {
        run_desktop();
        if (sel == 0) {
            run_paint();
        } else if (sel == 1) {
            run_demo();
        } else if (sel == 2) {
            run_echo();
        } else {
            run_about();
        }
    }
    return 0;
}
; ==========================================
; painter.asm - 四色键盘画笔 (测试汇编器基准文件)
; 操作：W/A/S/D 移动画笔，空格键(Space)切换颜色，C 键清屏
; ==========================================

        NOP
        NOP

start:
        CLR                     ; 清屏
        CLRK                    ; 清空键盘缓冲区
        LDI R1, 0x8080          ; R1 = 初始坐标 (Y=128, X=128)
        LDI R2, 0               ; R2 = 当前调色板索引 (0~3)
        LDI R3, palette         ; R3 = 调色板数据区首地址 (测试标签作为立即数)
        LDI R4, 1               ; R4 = 常量 1 (X轴步进)
        LDI R5, 256             ; R5 = 常量 0x0100 (Y轴步进)
        LDI R10, 0              ; R10 = 常量 0

draw_pixel:
        ADD R3, R2, R6          ; R6 = palette + index
        LODR R7, R6             ; R7 = RAM[R6] 读取当前颜色
        DRWR R1, R7             ; 在坐标 R1 处点亮颜色 R7
        STR R1, R7, 0x0050      ; 把最新坐标和颜色备份到 RAM[0x0050]

loop:
        READ R8                 ; 读取键盘 ASCII 码存入 R8
        SUB R8, R10, R0         ; 检查 R8 是否为 0
        BEQ loop                ; 无按键则继续轮询

        LDI R9, 119             ; 'w' (十进制立即数测试)
        SUB R8, R9, R0
        BEQ move_up

        LDI R9, 115             ; 's'
        SUB R8, R9, R0
        BEQ move_down

        LDI R9, 97              ; 'a'
        SUB R8, R9, R0
        BEQ move_left

        LDI R9, 100             ; 'd'
        SUB R8, R9, R0
        BEQ move_right

        LDI R9, 32              ; ' ' 空格键换色
        SUB R8, R9, R0
        BEQ next_color

        LDI R9, 0x63            ; 'c' 清屏 (十六进制立即数测试)
        SUB R8, R9, R0
        BNE loop
        CLR
        JMP draw_pixel

move_up:
        SUB R1, R5, R1          ; Y = Y - 1
        JMP draw_pixel

move_down:
        ADD R1, R5, R1          ; Y = Y + 1
        JMP draw_pixel

move_left:
        SUB R1, R4, R1          ; X = X - 1
        JMP draw_pixel

move_right:
        ADD R1, R4, R1          ; X = X + 1
        JMP draw_pixel

next_color:
        ADD R2, R4, R2          ; 颜色索引 + 1
        LDI R9, 4
        SUB R2, R9, R0          ; 满 4 则归零循环
        BNE draw_pixel
        LDI R2, 0
        JMP draw_pixel

; ==========================================
; 数据区：4 种 RGB565 颜色调色板
; ==========================================
        .org 0x0040
palette:
        .word 0x07E0            ; 0: 亮绿
        .word 0x07FF            ; 1: 亮青
        .word 0xFFE0            ; 2: 亮黄
        .word 0xF800            ; 3: 亮红
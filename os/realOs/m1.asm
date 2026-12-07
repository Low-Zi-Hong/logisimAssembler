    ; ===== M1 gfx : 绘图叶子函数 =====

; ---- gfx_fill_rect ----
; 输入 : R1=x R2=y R3=w R4=h R5=color(RGB565)，要求 w>=1 且 h>=1，且不越出 256x256
; 返回 : JMPR R14
; 破坏 : R6~R12（R1~R5 保持不变）
gfx_fill_rect:
    LDI R7, 8
    SHL R2, R7, R6              ; R6 = y << 8
    OR  R1, R6, R6              ; R6 = (y<<8)|x，当前行起点 YX
    LDI R11, 1                  ; 常量 1
    LDI R12, 0x100              ; 下一行增量
    ADD R4, R0, R8              ; R8 = 剩余行数 = h
gfr_row:
    ADD R3, R0, R9              ; R9 = 本行剩余像素 = w
    ADD R6, R0, R10             ; R10 = 当前像素 YX
gfr_col:
    DRWR R10, R5
    ADD R10, R11, R10           ; x++
    SUB R9, R11, R9             ; w-- 并刷新 ZF
    BNE gfr_col
    ADD R6, R12, R6             ; 行起点 y++
    SUB R8, R11, R8             ; h-- 并刷新 ZF
    BNE gfr_row
    JMPR R14

; ---- gfx_frame ----
; 输入 : R1=x R2=y R3=w R4=h R5=color R6=边框粗细 t；返回 R14
; 破坏 : R1~R12；会占用 RAM 0x1100~0x1105
; 内部因为要调用 gfx_fill_rect（它占用 R14），所以先把 R14 存进 RAM
gfx_frame:
    STR R14, R0, 0x1100         ; GFX_RET
    STR R1,  R0, 0x1101         ; GFX_X
    STR R2,  R0, 0x1102         ; GFX_Y
    STR R3,  R0, 0x1103         ; GFX_W
    STR R4,  R0, 0x1104         ; GFX_H
    STR R6,  R0, 0x1105         ; GFX_T

    ; 上边 : (x, y, w, t)
    ADD R6, R0, R4              ; h = t
    LDI R14, gff_1
    JMP gfx_fill_rect
gff_1:
    ; 下边 : (x, y+h-t, w, t)
    LOD R1, 0x1101
    LOD R2, 0x1102
    LOD R3, 0x1103
    LOD R4, 0x1104
    LOD R6, 0x1105
    ADD R2, R4, R2              ; y + h
    SUB R2, R6, R2              ; y + h - t
    ADD R6, R0, R4              ; h = t
    LDI R14, gff_2
    JMP gfx_fill_rect
gff_2:
    ; 左边 : (x, y, t, h)
    LOD R1, 0x1101
    LOD R2, 0x1102
    LOD R3, 0x1103
    LOD R4, 0x1104
    LOD R6, 0x1105
    ADD R6, R0, R3              ; w = t
    LDI R14, gff_3
    JMP gfx_fill_rect
gff_3:
    ; 右边 : (x+w-t, y, t, h)
    LOD R1, 0x1101
    LOD R2, 0x1102
    LOD R3, 0x1103
    LOD R4, 0x1104
    LOD R6, 0x1105
    ADD R1, R3, R1              ; x + w
    SUB R1, R6, R1              ; x + w - t
    ADD R6, R0, R3              ; w = t
    LDI R14, gff_4
    JMP gfx_fill_rect
gff_4:
    LOD R14, 0x1100
    JMPR R14

; ===== M2 desktop : 桌面绘制 + 选择框函数 =====

; ---- os_desktop ----
; 入口 : JMP os_desktop（M0 启动、应用退出都走这里，不返回）
; 流程 : CLR -> 任务栏 -> 4 个图标 -> 当前选中框 -> JMP os_kernel
; 破坏 : R1~R13，使用 RAM 0x1108
os_desktop:
    CLR

    ; ---- 任务栏 (0,240) 256x16 深灰 ----
    LDI R1, 0
    LDI R2, 240
    LDI R3, 256
    LDI R4, 16
    LDI R5, 0x4208
    LDI R14, dsk_bar1
    JMP gfx_fill_rect
dsk_bar1:
    ; ---- 任务栏左侧小方块 (4,244) 8x8 浅灰 ----
    LDI R1, 4
    LDI R2, 244
    LDI R3, 8
    LDI R4, 8
    LDI R5, 0xC618
    LDI R14, dsk_bar2
    JMP gfx_fill_rect
dsk_bar2:
    ; ---- 遍历图标表，画 SYS_ICON_N 个 32x32 图标 ----
    STR R0, R0, 0x1108          ; DESK_I = 0
dsk_loop:
    LOD R1, 0x1108              ; R1 = i
    LDI R7, 2
    SHL R1, R7, R6              ; R6 = i*4
    LDI R7, 0x1020
    ADD R6, R7, R6              ; R6 = &ICON_TABLE[i]
    LDI R11, 1
    LODR R8, R6                 ; x
    ADD R6, R11, R6
    LODR R9, R6                 ; y
    ADD R6, R11, R6
    LODR R5, R6                 ; color
    ADD R8, R0, R1              ; R1 = x
    ADD R9, R0, R2              ; R2 = y
    LDI R3, 32
    LDI R4, 32
    LDI R14, dsk_next
    JMP gfx_fill_rect
dsk_next:
    LOD R1, 0x1108
    LDI R11, 1
    ADD R1, R11, R1             ; i++
    STR R1, R0, 0x1108
    LOD R2, 0x1002              ; N
    SUB R1, R2, R13             ; i - N，刷新 ZF
    BNE dsk_loop

    ; ---- 画初始选中框(白) ----
    LOD R1, 0x1000              ; SYS_SEL
    LDI R2, 0xFFFF
    LDI R15, dsk_done
    JMP desk_sel_frame
dsk_done:
    LOD R1, 0x1000
    STR R1, R0, 0x1001          ; SYS_PREV = SYS_SEL
    JMP os_kernel               ; 进入主循环（M3）

; ---- desk_sel_frame ----
; 输入 : R1 = 图标序号, R2 = 颜色(白 0xFFFF 画框 / 黑 0x0000 擦框)
; 返回 : JMPR R15（R15 不被修改）
; 破坏 : R1~R13，使用 RAM 0x1100~0x1105
; 框 = (x-4, y-4) 40x40 粗 2px
desk_sel_frame:
    LDI R7, 2
    SHL R1, R7, R6              ; R6 = i*4
    LDI R7, 0x1020
    ADD R6, R7, R6              ; R6 = &ICON_TABLE[i]
    ADD R2, R0, R5              ; R5 = color（R2 之后会被覆盖）
    LDI R11, 1
    LODR R8, R6                 ; x
    ADD R6, R11, R6
    LODR R9, R6                 ; y
    LDI R7, 4
    SUB R8, R7, R1              ; R1 = x-4
    SUB R9, R7, R2              ; R2 = y-4
    LDI R3, 40
    LDI R4, 40
    LDI R6, 2                   ; 边框粗细
    LDI R14, dsf_ret
    JMP gfx_frame
dsf_ret:
    JMPR R15

; ===== M3 kernel : 主循环 / 按键分发 / 选择框移动 =====
; 入口 : JMP os_kernel（由 os_desktop 末尾进入，不返回）
; 按键 : w=0x77 上(-3)  s=0x73 下(+3)  a=0x61 左(-1)  d=0x64 右(+1)  空格=0x20 启动
; 破坏 : R1~R13，不使用 R14（desk_sel_frame 内部会用）
os_kernel:
    READ R1                     ; 读键盘队首，无键返回 0，并自动弹出
    ADD  R1, R0, R13            ; 刷新 ZF（结果丢进 R13）
    BEQ  os_kernel              ; 无按键，继续轮询
    STR  R1, R0, 0x1003         ; SYS_KEY = 当前键

    LDI  R6, 0x20
    SUB  R1, R6, R13
    BEQ  os_launch              ; 空格 -> 启动（M4）
    LDI  R6, 0x61
    SUB  R1, R6, R13
    BEQ  krn_left
    LDI  R6, 0x64
    SUB  R1, R6, R13
    BEQ  krn_right
    LDI  R6, 0x77
    SUB  R1, R6, R13
    BEQ  krn_up
    LDI  R6, 0x73
    SUB  R1, R6, R13
    BEQ  krn_down
    JMP  os_kernel              ; 其他键忽略

; ---- 计算新序号：输出 R2 = 新序号，R3 = 旧序号，然后 JMP krn_move ----
krn_left:                       ; sel==0 忽略，否则 sel-1
    LOD  R3, 0x1000
    ADD  R3, R0, R13
    BEQ  os_kernel
    LDI  R6, 1
    SUB  R3, R6, R2
    JMP  krn_move

krn_right:                      ; sel==N-1 忽略，否则 sel+1
    LOD  R3, 0x1000
    LOD  R4, 0x1002
    LDI  R6, 1
    SUB  R4, R6, R4             ; R4 = N-1
    SUB  R3, R4, R13
    BEQ  os_kernel
    ADD  R3, R6, R2
    JMP  krn_move

krn_up:                         ; sel-3 < 0 忽略
    LOD  R3, 0x1000
    LDI  R6, 3
    SUB  R3, R6, R2             ; R2 = sel-3，同时刷新 NF
    BLT  os_kernel
    JMP  krn_move

krn_down:                       ; sel+3 >= N 忽略
    LOD  R3, 0x1000
    LDI  R6, 3
    ADD  R3, R6, R2             ; R2 = sel+3
    LOD  R4, 0x1002
    SUB  R2, R4, R13            ; (sel+3) - N，NF=1 表示合法
    BLT  krn_move
    JMP  os_kernel

; ---- 擦旧框、更新变量、画新框 ----
krn_move:
    STR  R2, R0, 0x1000         ; SYS_SEL  = 新
    STR  R3, R0, 0x1001         ; SYS_PREV = 旧
    ADD  R3, R0, R1             ; R1 = 旧序号
    LDI  R2, 0x0000             ; 黑色擦除
    LDI  R15, krn_m1
    JMP  desk_sel_frame
krn_m1:
    LOD  R1, 0x1000            ; 新序号
    LDI  R2, 0xFFFF             ; 白色画框
    LDI  R15, krn_m2
    JMP  desk_sel_frame
krn_m2:
    JMP  os_kernel


; ===== M4 launcher : 按图标序号查表并跳进应用 =====
; 入口 : JMP os_launch（由 os_kernel 在按空格时进入，不返回）
; 输入 : RAM SYS_SEL(0x1000) = 图标序号
; 破坏 : R1~R8
os_launch:
    LOD  R1, 0x1000             ; R1 = sel
    LDI  R7, 2
    SHL  R1, R7, R6             ; R6 = sel*4
    LDI  R7, 0x1023             ; ICON_TABLE 第 0 项的 app_entry 字
    ADD  R6, R7, R6             ; R6 = 0x1023 + sel*4
    LODR R8, R6                 ; R8 = 应用入口地址
    JMPR R8                     ; 跳进应用

app_about: 
JMP os_desktop
halt_trap: 
JMP halt_trap

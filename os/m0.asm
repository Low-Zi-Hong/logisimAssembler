; ===== M0 boot : 复位入口，初始化系统变量与图标表 =====
NOP
NOP
boot:
    CLRK                        ; 清键盘残留队列

    ; ---- 系统变量 ----
    STR R0, R0, 0x1000          ; SYS_SEL      = 0
    STR R0, R0, 0x1001          ; SYS_PREV     = 0
    LDI R1, 4
    STR R1, R0, 0x1002          ; SYS_ICON_N   = 4
    STR R0, R0, 0x1003          ; SYS_KEY      = 0
    STR R0, R0, 0x1004          ; SAVE_R15_A   = 0
    STR R0, R0, 0x1005          ; SAVE_R15_B   = 0
    STR R0, R0, 0x1006          ; SAVE_R15_C   = 0

    ; ---- 图标表 ICON_TABLE @0x1020，每项 4 字: x, y, color, app_entry ----
    ; 图标 0 : 画板  (32,40)  红
    LDI R1, 32
    STR R1, R0, 0x1020
    LDI R1, 40
    STR R1, R0, 0x1021
    LDI R1, 0xF800
    STR R1, R0, 0x1022
    LDI R1, app_paint
    STR R1, R0, 0x1023

    ; 图标 1 : 演示  (104,40) 绿
    LDI R1, 104
    STR R1, R0, 0x1024
    LDI R1, 40
    STR R1, R0, 0x1025
    LDI R1, 0x07E0
    STR R1, R0, 0x1026
    LDI R1, app_demo
    STR R1, R0, 0x1027

    ; 图标 2 : 回显  (176,40) 蓝
    LDI R1, 176
    STR R1, R0, 0x1028
    LDI R1, 40
    STR R1, R0, 0x1029
    LDI R1, 0x001F
    STR R1, R0, 0x102A
    LDI R1, app_echo
    STR R1, R0, 0x102B

    ; 图标 3 : 关于  (32,120) 黄
    LDI R1, 32
    STR R1, R0, 0x102C
    LDI R1, 120
    STR R1, R0, 0x102D
    LDI R1, 0xFFE0
    STR R1, R0, 0x102E
    LDI R1, app_about
    STR R1, R0, 0x102F

    JMP os_desktop              ; 进入桌面绘制（M2）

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


; ===== App1 paint : 画板（简化版）=====
; 入口 : 由 os_launch JMPR 进入，R0=0
; 退出 : q -> JMP os_desktop
; RAM  : 0x1200 PNT_CX  光标列 0~23
;        0x1201 PNT_CY  光标行 0~23
;        0x1202 PNT_CI  当前色序号 0~5
;        0x1203 PNT_COL 当前色值
;        0x1204 PNT_PEN 1=落笔 0=抬笔
;        0x1210~0x1215 调色板 6 色
; 破坏 : R1~R13；子函数用 R15 返回，gfx 用 R14

app_paint:
    CLR
    STR R0, R0, 0x1200          ; CX = 0
    STR R0, R0, 0x1201          ; CY = 0
    STR R0, R0, 0x1202          ; CI = 0
    LDI R1, 1
    STR R1, R0, 0x1204          ; PEN = 落笔

    ; ---- 调色板 ----
    LDI R1, 0xFFFF
    STR R1, R0, 0x1210          ; 白
    STR R1, R0, 0x1203          ; COL = 白
    LDI R1, 0xF800
    STR R1, R0, 0x1211          ; 红
    LDI R1, 0x07E0
    STR R1, R0, 0x1212          ; 绿
    LDI R1, 0x001F
    STR R1, R0, 0x1213          ; 蓝
    LDI R1, 0xFFE0
    STR R1, R0, 0x1214          ; 黄
    LDI R1, 0x07FF
    STR R1, R0, 0x1215          ; 青

    ; ---- 画布外框 (28,20) 200x200 粗 2 灰 ----
    LDI R1, 28
    LDI R2, 20
    LDI R3, 200
    LDI R4, 200
    LDI R5, 0x8410
    LDI R6, 2
    LDI R14, pnt_i1
    JMP gfx_frame
pnt_i1:
    LDI R15, pnt_i2
    JMP pnt_status              ; 画状态块
pnt_i2:
    JMP pnt_after_move          ; 落笔则画出初始格，然后进主循环

; ---- 主循环 ----
pnt_main:
    READ R1
    ADD R1, R0, R13
    BEQ pnt_main                ; 无键
    LDI R6, 0x71
    SUB R1, R6, R13
    BEQ pnt_quit
    LDI R6, 0x20
    SUB R1, R6, R13
    BEQ pnt_pen
    LDI R6, 0x63
    SUB R1, R6, R13
    BEQ pnt_color
    LDI R6, 0x61
    SUB R1, R6, R13
    BEQ pnt_left
    LDI R6, 0x64
    SUB R1, R6, R13
    BEQ pnt_right
    LDI R6, 0x77
    SUB R1, R6, R13
    BEQ pnt_up
    LDI R6, 0x73
    SUB R1, R6, R13
    BEQ pnt_down
    JMP pnt_main

pnt_quit:
    JMP os_desktop

; ---- 空格：切换落笔/抬笔 ----
pnt_pen:
    LOD R1, 0x1204
    LDI R6, 1
    XOR R1, R6, R1              ; 0<->1
    STR R1, R0, 0x1204
    LDI R15, pnt_pen1
    JMP pnt_status
pnt_pen1:
    JMP pnt_after_move          ; 若变成落笔，立即在当前格落点

; ---- c：换色 ----
pnt_color:
    LOD R1, 0x1202
    LDI R6, 1
    ADD R1, R6, R1              ; CI+1
    LDI R6, 6
    SUB R1, R6, R13
    BNE pnt_c1
    LDI R1, 0                   ; 到 6 回绕为 0
pnt_c1:
    STR R1, R0, 0x1202
    LDI R6, 0x1210
    ADD R6, R1, R6
    LODR R2, R6
    STR R2, R0, 0x1203          ; COL = 调色板[CI]
    LDI R15, pnt_main
    JMP pnt_status              ; 只刷新状态块，不落点

; ---- 四向移动（边界忽略）----
pnt_left:
    LOD R1, 0x1200
    ADD R1, R0, R13
    BEQ pnt_main                ; CX==0
    LDI R6, 1
    SUB R1, R6, R1
    STR R1, R0, 0x1200
    JMP pnt_after_move
pnt_right:
    LOD R1, 0x1200
    LDI R6, 23
    SUB R1, R6, R13
    BEQ pnt_main                ; CX==23
    LDI R6, 1
    ADD R1, R6, R1
    STR R1, R0, 0x1200
    JMP pnt_after_move
pnt_up:
    LOD R1, 0x1201
    ADD R1, R0, R13
    BEQ pnt_main                ; CY==0
    LDI R6, 1
    SUB R1, R6, R1
    STR R1, R0, 0x1201
    JMP pnt_after_move
pnt_down:
    LOD R1, 0x1201
    LDI R6, 23
    SUB R1, R6, R13
    BEQ pnt_main                ; CY==23
    LDI R6, 1
    ADD R1, R6, R1
    STR R1, R0, 0x1201
    JMP pnt_after_move

; ---- 移动/落笔后：若落笔就画当前格，然后回主循环 ----
pnt_after_move:
    LOD R6, 0x1204
    ADD R6, R0, R13
    BEQ pnt_main                ; 抬笔：不画
    LDI R15, pnt_main
    JMP pnt_draw_cell

; ---- pnt_draw_cell : 在 (CX,CY) 画一格当前色 ----
; 返回 : JMPR R15   破坏 : R1~R12
pnt_draw_cell:
    LOD R1, 0x1200
    LDI R7, 3
    SHL R1, R7, R1              ; CX*8
    LDI R7, 32
    ADD R1, R7, R1              ; x = 32 + CX*8
    LOD R2, 0x1201
    LDI R7, 3
    SHL R2, R7, R2              ; CY*8
    LDI R7, 24
    ADD R2, R7, R2              ; y = 24 + CY*8
    LDI R3, 8
    LDI R4, 8
    LOD R5, 0x1203
    LDI R14, pdc_ret
    JMP gfx_fill_rect
pdc_ret:
    JMPR R15

; ---- pnt_status : 任务栏右侧 (240,244) 8x8 状态块 ----
; 落笔=当前色，抬笔=黑    返回 : JMPR R15   破坏 : R1~R12
pnt_status:
    LOD R5, 0x1203
    LOD R6, 0x1204
    ADD R6, R0, R13
    BNE pst_go                  ; 落笔：保持当前色
    LDI R5, 0x0000              ; 抬笔：黑
pst_go:
    LDI R1, 240
    LDI R2, 244
    LDI R3, 8
    LDI R4, 8
    LDI R14, pst_ret
    JMP gfx_fill_rect
pst_ret:
    JMPR R15
; ===== App2 demo : 彩条 + 键码灯 + 计数条 =====
; 入口 : 由 os_launch JMPR 进入，R0=0
; 退出 : q -> JMP os_desktop
; RAM  : 0x1200 DMO_KEY 最近按键   0x1201 DMO_CNT 计数条宽度(0~192, 步长 8)
;        0x1202 DMO_I 彩条循环号   0x1203 DMO_J 键码灯循环号
;        0x1220~0x1225 彩条颜色表
; 破坏 : R1~R13；子函数用 R15 返回，gfx 用 R14

app_demo:
    CLR
    STR R0, R0, 0x1200          ; KEY = 0
    STR R0, R0, 0x1201          ; CNT = 0
    STR R0, R0, 0x1202          ; I   = 0

    ; ---- 彩条颜色表 ----
    LDI R1, 0xF800
    STR R1, R0, 0x1220          ; 红
    LDI R1, 0x07E0
    STR R1, R0, 0x1221          ; 绿
    LDI R1, 0x001F
    STR R1, R0, 0x1222          ; 蓝
    LDI R1, 0xFFE0
    STR R1, R0, 0x1223          ; 黄
    LDI R1, 0x07FF
    STR R1, R0, 0x1224          ; 青
    LDI R1, 0xF81F
    STR R1, R0, 0x1225          ; 品红

    ; ---- 画 6 条彩条: x = 32 + i*32, y = 40, 32x24 ----
dmo_bar_loop:
    LOD R6, 0x1202              ; i
    LDI R7, 5
    SHL R6, R7, R1              ; i*32
    LDI R7, 32
    ADD R1, R7, R1              ; x = 32 + i*32
    LDI R7, 0x1220
    ADD R7, R6, R7
    LODR R5, R7                 ; color = 表[i]
    LDI R2, 40
    LDI R3, 32
    LDI R4, 24
    LDI R14, dmo_bar_next
    JMP gfx_fill_rect
dmo_bar_next:
    LOD R6, 0x1202
    LDI R7, 1
    ADD R6, R7, R6              ; i++
    STR R6, R0, 0x1202
    LDI R7, 6
    SUB R6, R7, R13
    BNE dmo_bar_loop

    ; ---- 初始画键码灯与计数条 ----
    LDI R15, dmo_init2
    JMP dmo_show_key
dmo_init2:
    LDI R15, dmo_main
    JMP dmo_show_bar

; ---- 主循环 ----
dmo_main:
    READ R1
    ADD R1, R0, R13
    BEQ dmo_main                ; 无键
    LDI R6, 0x71
    SUB R1, R6, R13
    BEQ dmo_quit
    STR R1, R0, 0x1200          ; KEY = 当前键
    LOD R2, 0x1201
    LDI R6, 8
    ADD R2, R6, R2              ; CNT += 8
    LDI R6, 200
    SUB R2, R6, R13
    BNE dmo_c1
    LDI R2, 0                   ; 到 200 回绕清零
dmo_c1:
    STR R2, R0, 0x1201
    LDI R15, dmo_m1
    JMP dmo_show_key
dmo_m1:
    LDI R15, dmo_main
    JMP dmo_show_bar

dmo_quit:
    JMP os_desktop

; ---- dmo_show_key : 画 7 个键码灯 ----
; 第 j 个灯 (j=0..6) 对应 bit(6-j)，x = 64 + j*16, y = 120, 12x12
; 取位: KEY 左移 (9+j) 位后 bit6-j 到达 bit15，用 BLT 判断
; 返回 : JMPR R15   破坏 : R1~R12
dmo_show_key:
    STR R0, R0, 0x1203          ; J = 0
dmo_k_loop:
    LOD R1, 0x1200              ; key
    LOD R6, 0x1203              ; j
    LDI R7, 9
    ADD R6, R7, R7              ; R7 = 9 + j
    LDI R5, 0x2104              ; 默认灭(深灰)，LDI 不影响下面的标志
    SHL R1, R7, R8              ; 刷新 NF = 目标位
    BLT dmo_k_on
    JMP dmo_k_draw
dmo_k_on:
    LDI R5, 0xFFFF              ; 亮(白)
dmo_k_draw:
    LOD R6, 0x1203
    LDI R7, 4
    SHL R6, R7, R1              ; j*16
    LDI R7, 64
    ADD R1, R7, R1              ; x = 64 + j*16
    LDI R2, 120
    LDI R3, 12
    LDI R4, 12
    LDI R14, dmo_k_next
    JMP gfx_fill_rect
dmo_k_next:
    LOD R6, 0x1203
    LDI R7, 1
    ADD R6, R7, R6              ; j++
    STR R6, R0, 0x1203
    LDI R7, 7
    SUB R6, R7, R13
    BNE dmo_k_loop
    JMPR R15

; ---- dmo_show_bar : 画计数条 (32,180) 192x12 ----
; 先画深灰底，再画 CNT 宽的绿条（CNT=0 时跳过，避免宽度 0 死循环）
; 返回 : JMPR R15   破坏 : R1~R12
dmo_show_bar:
    LDI R1, 32
    LDI R2, 180
    LDI R3, 192
    LDI R4, 12
    LDI R5, 0x2104
    LDI R14, dmo_b1
    JMP gfx_fill_rect
dmo_b1:
    LOD R3, 0x1201
    ADD R3, R0, R13
    BEQ dmo_b_ret               ; CNT==0 不画
    LDI R1, 32
    LDI R2, 180
    LDI R4, 12
    LDI R5, 0x07E0
    LDI R14, dmo_b_ret
    JMP gfx_fill_rect
dmo_b_ret:
    JMPR R15

; ===== App4a echo_font : 进入 echo、清字体表、写入 36 个字形 =====
; 入口 : 由 os_launch JMPR 进入，R0=0
; 出口 : JMP ech_start（4b）
; RAM  : 0x1200 ECH_CX  0x1201 ECH_CY   字体表 0x2020~0x207A（地址=0x2000+ASCII）
; 字形 : 15 bit，行优先，bit14=左上，bit0=右下，每行 3 bit
; 破坏 : R1, R6, R7, R11, R13

app_echo:
    CLR
    STR R0, R0, 0x1200          ; CX = 0
    STR R0, R0, 0x1201          ; CY = 0

    ; ---- 字体表 0x2020~0x207A 先清零 ----
    LDI R6, 0x2020
    LDI R7, 0x207B
    LDI R11, 1
ech_zero:
    STRR R0, R6
    ADD R6, R11, R6
    SUB R6, R7, R13
    BNE ech_zero

    ; ---- 数字 0~9 ----
    LDI R1, 0x7B6F
    STR R1, R0, 0x2030          ; 0
    LDI R1, 0x2C97
    STR R1, R0, 0x2031          ; 1
    LDI R1, 0x62A7
    STR R1, R0, 0x2032          ; 2
    LDI R1, 0x628E
    STR R1, R0, 0x2033          ; 3
    LDI R1, 0x5BC9
    STR R1, R0, 0x2034          ; 4
    LDI R1, 0x798E
    STR R1, R0, 0x2035          ; 5
    LDI R1, 0x39EF
    STR R1, R0, 0x2036          ; 6
    LDI R1, 0x7292
    STR R1, R0, 0x2037          ; 7
    LDI R1, 0x7BEF
    STR R1, R0, 0x2038          ; 8
    LDI R1, 0x7BCE
    STR R1, R0, 0x2039          ; 9

    ; ---- 字母 a~z ----
    LDI R1, 0x2BED
    STR R1, R0, 0x2061          ; a
    LDI R1, 0x6BAE
    STR R1, R0, 0x2062          ; b
    LDI R1, 0x3923
    STR R1, R0, 0x2063          ; c
    LDI R1, 0x6B6E
    STR R1, R0, 0x2064          ; d
    LDI R1, 0x79A7
    STR R1, R0, 0x2065          ; e
    LDI R1, 0x79A4
    STR R1, R0, 0x2066          ; f
    LDI R1, 0x396B
    STR R1, R0, 0x2067          ; g
    LDI R1, 0x5BED
    STR R1, R0, 0x2068          ; h
    LDI R1, 0x7497
    STR R1, R0, 0x2069          ; i
    LDI R1, 0x126A
    STR R1, R0, 0x206A          ; j
    LDI R1, 0x5BAD
    STR R1, R0, 0x206B          ; k
    LDI R1, 0x4927
    STR R1, R0, 0x206C          ; l
    LDI R1, 0x5FED
    STR R1, R0, 0x206D          ; m
    LDI R1, 0x6B6D
    STR R1, R0, 0x206E          ; n
    LDI R1, 0x2B6A
    STR R1, R0, 0x206F          ; o
    LDI R1, 0x6BA4
    STR R1, R0, 0x2070          ; p
    LDI R1, 0x2B59
    STR R1, R0, 0x2071          ; q
    LDI R1, 0x6BAD
    STR R1, R0, 0x2072          ; r
    LDI R1, 0x388E
    STR R1, R0, 0x2073          ; s
    LDI R1, 0x7492
    STR R1, R0, 0x2074          ; t
    LDI R1, 0x5B6F
    STR R1, R0, 0x2075          ; u
    LDI R1, 0x5B6A
    STR R1, R0, 0x2076          ; v
    LDI R1, 0x5BFD
    STR R1, R0, 0x2077          ; w
    LDI R1, 0x5AAD
    STR R1, R0, 0x2078          ; x
    LDI R1, 0x5A92
    STR R1, R0, 0x2079          ; y
    LDI R1, 0x72A7
    STR R1, R0, 0x207A          ; z

    JMP ech_start
; ===== App4b echo_main : 键盘回显主逻辑 + 绘制函数 =====
; 退出 : ESC(0x1B) 或 `(0x60) -> JMP os_desktop
; RAM  : 0x1200 CX(0~20)  0x1201 CY(0~11)  0x1202 CH 当前键  0x1203 GLY 字形
;        0x1204 K 像素序号  0x1205 PX  0x1206 PY  0x1207 PC 列(0~2)  0x1208 PR 行(0~4)
; 约定 : 本模块函数用 R15 返回，内部调 gfx 用 R14，ech_calc 用 R12 返回
; 破坏 : R1~R13

ech_start:
    LDI R5, 0xFFFF
    LDI R15, ech_main
    JMP ech_cursor              ; 画初始光标

; ---- 主循环 ----
ech_main:
    READ R1
    ADD R1, R0, R13
    BEQ ech_main                ; 无键
    STR R1, R0, 0x1202          ; CH = 当前键
    LDI R6, 0x1B
    SUB R1, R6, R13
    BEQ ech_quit
    LDI R6, 0x60
    SUB R1, R6, R13
    BEQ ech_quit
    LDI R6, 0x08
    SUB R1, R6, R13
    BEQ ech_bs
    LDI R6, 0x0D
    SUB R1, R6, R13
    BEQ ech_nl
    LDI R6, 0x20
    SUB R1, R6, R13
    BLT ech_main                ; <0x20 其他控制键忽略
    LDI R6, 0x7B
    SUB R1, R6, R13
    BLT ech_type                ; <=0x7A 可处理
    JMP ech_main                ; >0x7A 忽略

ech_quit:
    JMP os_desktop

; ---- 输入字符：擦光标 -> 画字形 -> 右移 -> 画光标 ----
ech_type:
    LDI R5, 0x0000
    LDI R15, ety_1
    JMP ech_cursor
ety_1:
    LDI R15, ety_2
    JMP ech_glyph
ety_2:
    LOD R1, 0x1200
    LDI R6, 1
    ADD R1, R6, R1
    STR R1, R0, 0x1200          ; CX++
    LDI R6, 21
    SUB R1, R6, R13
    BNE ech_cur                 ; 未到行尾
ech_newline:                    ; 前提：光标已擦除
    STR R0, R0, 0x1200          ; CX = 0
    LOD R1, 0x1201
    LDI R6, 1
    ADD R1, R6, R1
    STR R1, R0, 0x1201          ; CY++
    LDI R6, 12
    SUB R1, R6, R13
    BNE ech_cur
    CLR                         ; 写满：清屏回左上角
    STR R0, R0, 0x1201          ; CY = 0
ech_cur:
    LDI R5, 0xFFFF
    LDI R15, ech_main
    JMP ech_cursor

; ---- 回车 ----
ech_nl:
    LDI R5, 0x0000
    LDI R15, enl_1
    JMP ech_cursor
enl_1:
    JMP ech_newline

; ---- 退格 ----
ech_bs:
    LDI R5, 0x0000
    LDI R15, ebs_1
    JMP ech_cursor              ; 先擦光标
ebs_1:
    LOD R1, 0x1200
    ADD R1, R0, R13
    BNE ebs_dec                 ; CX != 0
    LOD R2, 0x1201
    ADD R2, R0, R13
    BEQ ech_cur                 ; 已在 (0,0)，只重画光标
    LDI R6, 1
    SUB R2, R6, R2
    STR R2, R0, 0x1201          ; CY--
    LDI R1, 20
    STR R1, R0, 0x1200          ; CX = 20（上一行行尾）
    JMP ebs_clr
ebs_dec:
    LDI R6, 1
    SUB R1, R6, R1
    STR R1, R0, 0x1200          ; CX--
ebs_clr:
    LDI R15, ebs_2
    JMP ech_erase_cell
ebs_2:
    JMP ech_cur

; ---- ech_calc : 当前 (CX,CY) -> 像素坐标 ----
; x = 2 + CX*12   y = 8 + CY*18
; 输出 : R1=x R2=y   返回 : JMPR R12   破坏 : R6~R9
ech_calc:
    LOD R6, 0x1200
    LDI R7, 3
    SHL R6, R7, R8              ; CX*8
    LDI R7, 2
    SHL R6, R7, R9              ; CX*4
    ADD R8, R9, R1              ; CX*12
    LDI R7, 2
    ADD R1, R7, R1              ; x
    LOD R6, 0x1201
    LDI R7, 4
    SHL R6, R7, R8              ; CY*16
    LDI R7, 1
    SHL R6, R7, R9              ; CY*2
    ADD R8, R9, R2              ; CY*18
    LDI R7, 8
    ADD R2, R7, R2              ; y
    JMPR R12

; ---- ech_cursor : 在当前格下方画 9x3 光标条，颜色 R5 ----
; 返回 : JMPR R15   破坏 : R1~R12
ech_cursor:
    LDI R12, ecu_1
    JMP ech_calc
ecu_1:
    LDI R7, 15
    ADD R2, R7, R2              ; y + 15
    LDI R3, 9
    LDI R4, 3
    LDI R14, ecu_2
    JMP gfx_fill_rect
ecu_2:
    JMPR R15

; ---- ech_erase_cell : 当前格 9x15 涂黑 ----
; 返回 : JMPR R15   破坏 : R1~R12
ech_erase_cell:
    LDI R12, eec_1
    JMP ech_calc
eec_1:
    LDI R3, 9
    LDI R4, 15
    LDI R5, 0x0000
    LDI R14, eec_2
    JMP gfx_fill_rect
eec_2:
    JMPR R15

; ---- ech_glyph : 把 RAM CH 对应字形画在当前格，白色 ----
; 返回 : JMPR R15   破坏 : R1~R13
ech_glyph:
    LOD R1, 0x1202
    LDI R6, 0x2000
    ADD R6, R1, R6              ; 字体表地址 = 0x2000 + ASCII
    LODR R8, R6
    STR R8, R0, 0x1203          ; GLY
    LDI R12, egl_a
    JMP ech_calc
egl_a:
    STR R1, R0, 0x1205          ; PX
    STR R2, R0, 0x1206          ; PY
    STR R0, R0, 0x1204          ; K  = 0
    STR R0, R0, 0x1207          ; PC = 0
    STR R0, R0, 0x1208          ; PR = 0
egl_loop:
    LOD R1, 0x1203
    LOD R6, 0x1204
    LDI R7, 1
    ADD R6, R7, R7              ; R7 = K+1
    SHL R1, R7, R8              ; 第 K 个像素(bit 14-K)移到 bit15
    BLT egl_on
    JMP egl_next
egl_on:
    LOD R6, 0x1207
    LDI R7, 1
    SHL R6, R7, R8
    ADD R8, R6, R8              ; PC*3
    LOD R1, 0x1205
    ADD R1, R8, R1              ; x = PX + PC*3
    LOD R6, 0x1208
    LDI R7, 1
    SHL R6, R7, R8
    ADD R8, R6, R8              ; PR*3
    LOD R2, 0x1206
    ADD R2, R8, R2              ; y = PY + PR*3
    LDI R3, 3
    LDI R4, 3
    LDI R5, 0xFFFF
    LDI R14, egl_next
    JMP gfx_fill_rect
egl_next:
    LOD R6, 0x1207
    LDI R7, 1
    ADD R6, R7, R6              ; PC++
    LDI R8, 3
    SUB R6, R8, R13
    BNE egl_nc
    LDI R6, 0                   ; 换行
    LOD R9, 0x1208
    ADD R9, R7, R9
    STR R9, R0, 0x1208          ; PR++
egl_nc:
    STR R6, R0, 0x1207
    LOD R6, 0x1204
    LDI R7, 1
    ADD R6, R7, R6              ; K++
    STR R6, R0, 0x1204
    LDI R8, 15
    SUB R6, R8, R13
    BNE egl_loop
    JMPR R15
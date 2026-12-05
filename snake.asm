; ============ Snake for 32-bit custom CPU ============
; R0 = 0 全程不改；R15 = 一级返回；R14 = BLOCK 的返回
NOP
NOP

; ---------- 字体表 (3x5, 15bit, 每行3bit) ----------
LDI R1, 0x7B6F
STR R1, R0, 0x1010      ; 0
LDI R1, 0x2C97
STR R1, R0, 0x1011      ; 1
LDI R1, 0x73E7
STR R1, R0, 0x1012      ; 2
LDI R1, 0x73CF
STR R1, R0, 0x1013      ; 3
LDI R1, 0x5BC9
STR R1, R0, 0x1014      ; 4
LDI R1, 0x79CF
STR R1, R0, 0x1015      ; 5
LDI R1, 0x79EF
STR R1, R0, 0x1016      ; 6
LDI R1, 0x7249
STR R1, R0, 0x1017      ; 7
LDI R1, 0x7BEF
STR R1, R0, 0x1018      ; 8
LDI R1, 0x7BCF
STR R1, R0, 0x1019      ; 9
LDI R1, 0xACE1
STR R1, R0, 0x1009      ; RND 种子

; ================= 开始/重新开始 =================
START:
CLR
CLRK
LDI R3, 0xFFFF
LDI R15, s_l1
JMP DRAW_LINE           ; 白色分隔线
s_l1:
; ---- 清占用表 ----
LDI R1, 0x2000
LDI R2, 0x2400
LDI R3, 1
clr_map:
STRR R0, R1
ADD R1, R3, R1
SUB R1, R2, R4
BNE clr_map
; ---- 变量初始化 ----
LDI R1, 12
STR R1, R0, 0x1000      ; HX
LDI R1, 16
STR R1, R0, 0x1001      ; HY
LDI R1, 1
STR R1, R0, 0x1002      ; DX=1
STR R0, R0, 0x1003      ; DY=0
STR R0, R0, 0x1005      ; TAILP=0
STR R0, R0, 0x1008      ; SCORE=0
STR R0, R0, 0x100A      ; KEY=0
LDI R1, 2
STR R1, R0, 0x1004      ; HEADP=2
; ---- 初始蛇身 (10,16)(11,16)(12,16) idx=0x20A.. ----
LDI R1, 0x20A
STR R1, R0, 0x3000
LDI R1, 0x20B
STR R1, R0, 0x3001
LDI R1, 0x20C
STR R1, R0, 0x3002
LDI R1, 1
STR R1, R0, 0x220A
STR R1, R0, 0x220B
STR R1, R0, 0x220C
; ---- 画初始蛇 ----
LDI R1, 10
LDI R2, 16
LDI R4, 0x07E0
LDI R15, s_c1
JMP DRAW_CELL
s_c1:
LDI R1, 11
LDI R2, 16
LDI R4, 0x07E0
LDI R15, s_c2
JMP DRAW_CELL
s_c2:
LDI R1, 12
LDI R2, 16
LDI R4, 0x07E0
LDI R15, s_c3
JMP DRAW_CELL
s_c3:
LDI R15, s_sc
JMP DRAW_SCORE
s_sc:
LDI R15, LOOP
JMP PLACE_FOOD          ; 放食物后进入主循环

; ================= 主循环 =================
LOOP:
; ---- 延时 + 轮询按键 (调 0x2000 改速度) ----
LDI R1, 0x0010
delay:
READ R2
SUB R2, R0, R3
BEQ nokey
STR R2, R0, 0x100A      ; 记录最近按键
LOD R5, 0x1009
XOR R5, R1, R5          ; 按键时刻混入随机数
STR R5, R0, 0x1009
nokey:
LDI R4, 1
SUB R1, R4, R1
BNE delay

; ---- 处理按键 ----
LOD R1, 0x100A
STR R0, R0, 0x100A
LDI R2, 0x77            ; 'w'
SUB R1, R2, R3
BEQ key_w
LDI R2, 0x73            ; 's'
SUB R1, R2, R3
BEQ key_s
LDI R2, 0x61            ; 'a'
SUB R1, R2, R3
BEQ key_a
LDI R2, 0x64            ; 'd'
SUB R1, R2, R3
BEQ key_d
JMP move

key_w:                  ; 上: DY=-1，若正在向下则忽略
LOD R4, 0x1003
LDI R5, 1
SUB R4, R5, R6
BEQ move
STR R0, R0, 0x1002
LDI R4, 0xFFFF
STR R4, R0, 0x1003
JMP move
key_s:                  ; 下: DY=1，若正在向上则忽略
LOD R4, 0x1003
LDI R5, 0xFFFF
SUB R4, R5, R6
BEQ move
STR R0, R0, 0x1002
LDI R4, 1
STR R4, R0, 0x1003
JMP move
key_a:                  ; 左: DX=-1，若正在向右则忽略
LOD R4, 0x1002
LDI R5, 1
SUB R4, R5, R6
BEQ move
LDI R4, 0xFFFF
STR R4, R0, 0x1002
STR R0, R0, 0x1003
JMP move
key_d:                  ; 右: DX=1，若正在向左则忽略
LOD R4, 0x1002
LDI R5, 0xFFFF
SUB R4, R5, R6
BEQ move
LDI R4, 1
STR R4, R0, 0x1002
STR R0, R0, 0x1003
JMP move

; ---- 移动 ----
move:
LOD R1, 0x1000
LOD R2, 0x1002
ADD R1, R2, R1          ; nx
BLT die                 ; nx<0
LDI R3, 32
SUB R1, R3, R4
BEQ die                 ; nx==32
LOD R5, 0x1001
LOD R6, 0x1003
ADD R5, R6, R5          ; ny
LDI R3, 3
SUB R5, R3, R4
BLT die                 ; ny<3
LDI R3, 32
SUB R5, R3, R4
BEQ die                 ; ny==32
STR R1, R0, 0x1000
STR R5, R0, 0x1001
LDI R3, 5
SHL R5, R3, R6
ADD R6, R1, R6          ; R6 = idx = ny*32+nx
LDI R3, 0x2000
ADD R3, R6, R7          ; R7 = 占用表地址
LODR R8, R7
SUB R8, R0, R9
BNE die                 ; 撞到自己
; 入环形缓冲
LOD R8, 0x1004
LDI R9, 1
ADD R8, R9, R8
LDI R10, 6
SHL R8, R10, R8
SHR R8, R10, R8         ; 模 1024
STR R8, R0, 0x1004
LDI R9, 0x3000
ADD R9, R8, R9
STRR R6, R9
LDI R9, 1
STRR R9, R7             ; 标记占用
; 画新蛇头
LOD R1, 0x1000
LOD R2, 0x1001
LDI R4, 0x07E0
LDI R15, after_head
JMP DRAW_CELL
after_head:
; ---- 吃食物? ----
LOD R1, 0x1000
LOD R2, 0x1006
SUB R1, R2, R3
BNE no_eat
LOD R1, 0x1001
LOD R2, 0x1007
SUB R1, R2, R3
BNE no_eat
LOD R1, 0x1008
LDI R2, 1
ADD R1, R2, R1
STR R1, R0, 0x1008      ; score++
LDI R15, eat_a
JMP DRAW_SCORE
eat_a:
LDI R15, LOOP
JMP PLACE_FOOD          ; 不删尾 = 变长

no_eat:                 ; 删尾
LOD R1, 0x1005
LDI R2, 0x3000
ADD R2, R1, R2
LODR R3, R2             ; R3 = 尾部 idx
LDI R4, 1
ADD R1, R4, R1
LDI R5, 6
SHL R1, R5, R1
SHR R1, R5, R1
STR R1, R0, 0x1005
LDI R4, 0x2000
ADD R4, R3, R4
STRR R0, R4             ; 清占用
LDI R5, 11
SHL R3, R5, R1
SHR R1, R5, R1          ; gx = idx & 31
LDI R5, 5
SHR R3, R5, R2          ; gy = idx >> 5
LDI R4, 0x0000
LDI R15, LOOP
JMP DRAW_CELL

; ================= 死亡 =================
die:
LDI R3, 0xF800
LDI R15, die_a
JMP DRAW_LINE           ; 红线表示 Game Over
die_a:
CLRK
die_wait:
READ R1
SUB R1, R0, R2
BEQ die_wait
JMP START

; ================= 子程序 =================
; BLOCK: R1=y0 R2=x0 R3=size R4=color, 返回 R14
; 破坏 R5 R6 R8 R9 R10 R11；保留 R1-R4 R7 R12 R13
BLOCK:
LDI R8, 1
LDI R5, 0
blk_y:
ADD R1, R5, R9
LDI R11, 8
SHL R9, R11, R10        ; 行基址 (y<<8)
LDI R6, 0
blk_x:
ADD R2, R6, R9
OR R10, R9, R9
DRWR R9, R4
ADD R6, R8, R6
SUB R6, R3, R9
BNE blk_x
ADD R5, R8, R5
SUB R5, R3, R9
BNE blk_y
JMPR R14

; DRAW_CELL: R1=gx R2=gy R4=color, 返回 R15 (尾调用 BLOCK)
DRAW_CELL:
LDI R5, 3
SHL R1, R5, R6          ; x0 = gx*8
SHL R2, R5, R7          ; y0 = gy*8
ADD R7, R0, R1
ADD R6, R0, R2
LDI R3, 7
ADD R15, R0, R14
JMP BLOCK

; DRAW_LINE: R3=color，画 y=23 整行，返回 R15
DRAW_LINE:
LDI R1, 0x1700
LDI R2, 0x1800
LDI R4, 1
dl_loop:
DRWR R1, R3
ADD R1, R4, R1
SUB R1, R2, R5
BNE dl_loop
JMPR R15

; PLACE_FOOD: 随机放食物并画出，返回 R15 (尾调用 DRAW_CELL)
PLACE_FOOD:
pf_try:
LOD R1, 0x1009
LDI R2, 2
SHL R1, R2, R3
ADD R1, R3, R1
LDI R4, 1
ADD R1, R4, R1          ; rnd = rnd*5+1
STR R1, R0, 0x1009
LDI R5, 11
SHR R1, R5, R6          ; fx = 高5位
LDI R5, 5
SHL R1, R5, R7
LDI R5, 11
SHR R7, R5, R7          ; fy = 0..31
LDI R5, 3
SUB R7, R5, R8
BLT pf_fix
JMP pf_chk
pf_fix:
ADD R7, R5, R7          ; fy<3 则 +3
pf_chk:
LDI R5, 5
SHL R7, R5, R8
ADD R8, R6, R8
LDI R9, 0x2000
ADD R9, R8, R9
LODR R10, R9
SUB R10, R0, R11
BNE pf_try              ; 落在蛇身上则重来
STR R6, R0, 0x1006
STR R7, R0, 0x1007
ADD R6, R0, R1
ADD R7, R0, R2
LDI R4, 0xF800
JMP DRAW_CELL

; DRAW_SCORE: 3 位数字，返回 R15
DRAW_SCORE:
STR R15, R0, 0x100E
LOD R1, 0x1008
LDI R5, 1
LDI R2, 0
LDI R3, 100
ds_h:
SUB R1, R3, R4
BLT ds_h_end
ADD R4, R0, R1
ADD R2, R5, R2
JMP ds_h
ds_h_end:
STR R2, R0, 0x1020
LDI R2, 0
LDI R3, 10
ds_t:
SUB R1, R3, R4
BLT ds_t_end
ADD R4, R0, R1
ADD R2, R5, R2
JMP ds_t
ds_t_end:
STR R2, R0, 0x1021
STR R1, R0, 0x1022
LOD R2, 0x1020
LDI R1, 8
LDI R15, ds_d1
JMP DRAW_DIGIT
ds_d1:
LOD R2, 0x1021
LDI R1, 20
LDI R15, ds_d2
JMP DRAW_DIGIT
ds_d2:
LOD R2, 0x1022
LDI R1, 32
LDI R15, ds_d3
JMP DRAW_DIGIT
ds_d3:
LOD R15, 0x100E
JMPR R15

; DRAW_DIGIT: R1=起点x(像素) R2=数字，返回 R15
DRAW_DIGIT:
LDI R3, 0x1010
ADD R3, R2, R3
LODR R12, R3            ; R12 = 字形
STR R1, R0, 0x100C
LDI R1, 4               ; y 起点
LDI R13, 5              ; 5 行
dd_row:
LOD R2, 0x100C
LDI R7, 3               ; 3 列
dd_col:
LDI R3, 1
SHL R12, R3, R12        ; 最高位移入 NF
LDI R4, 0xFFFF
BLT dd_draw
LDI R4, 0x0000
dd_draw:
LDI R3, 3
LDI R14, dd_back
JMP BLOCK
dd_back:
LDI R3, 3
ADD R2, R3, R2
LDI R3, 1
SUB R7, R3, R7
BNE dd_col
LDI R3, 3
ADD R1, R3, R1
LDI R3, 1
SUB R13, R3, R13
BNE dd_row
JMPR R15

halt_trap:
JMP halt_trap
; ============ Tetris V1 ============
; R0 = 0 全程不改；R15 = 一级返回；R14 = BLOCK/DRAW_CELL 返回
NOP
NOP

; ---------- 数字字体 (同 snake) ----------
LDI R1, 0x7B6F
STR R1, R0, 0x1010
LDI R1, 0x2C97
STR R1, R0, 0x1011
LDI R1, 0x73E7
STR R1, R0, 0x1012
LDI R1, 0x73CF
STR R1, R0, 0x1013
LDI R1, 0x5BC9
STR R1, R0, 0x1014
LDI R1, 0x79CF
STR R1, R0, 0x1015
LDI R1, 0x79EF
STR R1, R0, 0x1016
LDI R1, 0x7249
STR R1, R0, 0x1017
LDI R1, 0x7BEF
STR R1, R0, 0x1018
LDI R1, 0x7BCF
STR R1, R0, 0x1019
LDI R1, 0xACE1
STR R1, R0, 0x1005      ; RND 种子

; ---------- 方块表 [piece*4+rot] 顺序 I O T S Z J L ----------
LDI R1, 0x0F00
STR R1, R0, 0x1100
LDI R1, 0x2222
STR R1, R0, 0x1101
LDI R1, 0x00F0
STR R1, R0, 0x1102
LDI R1, 0x4444
STR R1, R0, 0x1103
LDI R1, 0x0660          ; O x4
STR R1, R0, 0x1104
STR R1, R0, 0x1105
STR R1, R0, 0x1106
STR R1, R0, 0x1107
LDI R1, 0x4E00          ; T
STR R1, R0, 0x1108
LDI R1, 0x4640
STR R1, R0, 0x1109
LDI R1, 0x0E40
STR R1, R0, 0x110A
LDI R1, 0x4C40
STR R1, R0, 0x110B
LDI R1, 0x6C00          ; S
STR R1, R0, 0x110C
LDI R1, 0x4620
STR R1, R0, 0x110D
LDI R1, 0x06C0
STR R1, R0, 0x110E
LDI R1, 0x8C40
STR R1, R0, 0x110F
LDI R1, 0xC600          ; Z
STR R1, R0, 0x1110
LDI R1, 0x2640
STR R1, R0, 0x1111
LDI R1, 0x0C60
STR R1, R0, 0x1112
LDI R1, 0x4C80
STR R1, R0, 0x1113
LDI R1, 0x8E00          ; J
STR R1, R0, 0x1114
LDI R1, 0x6440
STR R1, R0, 0x1115
LDI R1, 0x0E20
STR R1, R0, 0x1116
LDI R1, 0x44C0
STR R1, R0, 0x1117
LDI R1, 0x2E00          ; L
STR R1, R0, 0x1118
LDI R1, 0x4460
STR R1, R0, 0x1119
LDI R1, 0x0E80
STR R1, R0, 0x111A
LDI R1, 0xC440
STR R1, R0, 0x111B

; ================= 开始 / 重新开始 =================
START:
CLR
CLRK
; ---- 边框 ----
LDI R1, 0x286B
LDI R2, 0x2894
LDI R3, 81
LDI R4, 0xFFFF
LDI R5, 1
LDI R6, 0x100
bd_v:
DRWR R1, R4
DRWR R2, R4
ADD R1, R6, R1
ADD R2, R6, R2
SUB R3, R5, R3
BNE bd_v
LDI R1, 0x786B
LDI R3, 42
bd_h:
DRWR R1, R4
ADD R1, R5, R1
SUB R3, R5, R3
BNE bd_h
; ---- 清占用表 ----
LDI R1, 0x2000
LDI R2, 0x2140
LDI R3, 1
clr_map:
STRR R0, R1
ADD R1, R3, R1
SUB R1, R2, R4
BNE clr_map
STR R0, R0, 0x1004      ; score = 0
LDI R15, st_a
JMP DRAW_SCORE
st_a:
LDI R15, st_b
JMP SPAWN
st_b:
LDI R2, 1               ; mode 1 = 画
LDI R4, 0xFFE0
LDI R15, LOOP
JMP DRAWP

; ================= 主循环 =================
LOOP:
LDI R1, 0x0001          ; 重力间隔 (越小越快)
STR R1, R0, 0x1023
poll:
READ R2
SUB R2, R0, R3
BEQ nokey
LOD R4, 0x1005
XOR R4, R2, R4          ; 按键混入随机数
STR R4, R0, 0x1005
LDI R3, 0x61            ; 'a'
SUB R2, R3, R4
BEQ do_left
LDI R3, 0x64            ; 'd'
SUB R2, R3, R4
BEQ do_right
LDI R3, 0x77            ; 'w'
SUB R2, R3, R4
BEQ do_rot
LDI R3, 0x73            ; 's'
SUB R2, R3, R4
BEQ gravity
nokey:
LOD R1, 0x1023
LDI R2, 1
SUB R1, R2, R1
STR R1, R0, 0x1023
BNE poll
; 计数到 0 -> 重力 (fall through)

gravity:                ; TX=PX TY=PY+1 TROT=ROT
LOD R1, 0x1000
STR R1, R0, 0x1006
LOD R1, 0x1001
LDI R2, 1
ADD R1, R2, R1
STR R1, R0, 0x1007
LOD R1, 0x1003
STR R1, R0, 0x1008
LDI R15, gr_a
JMP TRY
gr_a:
SUB R1, R0, R2
BNE lock_piece          ; 碰撞 -> 锁定
JMP tm_ok

do_left:
LOD R1, 0x1000
LDI R2, 1
SUB R1, R2, R1
STR R1, R0, 0x1006
LOD R1, 0x1001
STR R1, R0, 0x1007
LOD R1, 0x1003
STR R1, R0, 0x1008
JMP try_move

do_right:
LOD R1, 0x1000
LDI R2, 1
ADD R1, R2, R1
STR R1, R0, 0x1006
LOD R1, 0x1001
STR R1, R0, 0x1007
LOD R1, 0x1003
STR R1, R0, 0x1008
JMP try_move

do_rot:
LOD R1, 0x1000
STR R1, R0, 0x1006
LOD R1, 0x1001
STR R1, R0, 0x1007
LOD R1, 0x1003
LDI R2, 1
ADD R1, R2, R1          ; rot+1
LDI R2, 4
SUB R1, R2, R3
BNE rot_set
LDI R1, 0               ; 等于 4 -> 回到 0
rot_set:
STR R1, R0, 0x1008
JMP try_move

try_move:
LDI R15, tm_a
JMP TRY
tm_a:
SUB R1, R0, R2
BNE nokey               ; 撞了就不动
tm_ok:                  ; 先备份试探值 -> 擦旧 -> 更新 -> 画新
LOD R1, 0x1006
STR R1, R0, 0x1026
LOD R1, 0x1007
STR R1, R0, 0x1027
LOD R1, 0x1008
STR R1, R0, 0x1028
LDI R2, 1
LDI R4, 0
LDI R15, tm_b
JMP DRAWP
tm_b:
LOD R1, 0x1026
STR R1, R0, 0x1000
LOD R1, 0x1027
STR R1, R0, 0x1001
LOD R1, 0x1028
STR R1, R0, 0x1003
LDI R2, 1
LDI R4, 0xFFE0
LDI R15, LOOP
JMP DRAWP

; ================= 锁定 + 消行 =================
lock_piece:
LDI R2, 2               ; mode 2 = 写占用表并画
LDI R4, 0x07E0
LDI R15, lk_a
JMP DRAWP
lk_a:
STR R0, R0, 0x1024
LDI R1, 19              ; y 从底往上
cl_row:
LDI R2, 4
SHL R1, R2, R3
LDI R2, 0x2000
ADD R3, R2, R3          ; R3 = 行基址
LDI R4, 0
cl_chk:
ADD R3, R4, R5
LODR R6, R5
SUB R6, R0, R7
BEQ cl_next             ; 有空格 -> 不满
LDI R7, 1
ADD R4, R7, R4
LDI R7, 10
SUB R4, R7, R7
BNE cl_chk
; ---- 满行: 上面所有行下移一行 ----
LDI R2, 15
ADD R3, R2, R2          ; a = base+15
LDI R6, 0x200F
LDI R7, 16
LDI R8, 1
cl_cp:
SUB R2, R6, R4
BEQ cl_cpd
SUB R2, R7, R5
LODR R9, R5
STRR R9, R2             ; map[a] = map[a-16]
SUB R2, R8, R2
JMP cl_cp
cl_cpd:
LDI R2, 0x2000          ; 清第 0 行
LDI R6, 0x2010
cl_z:
STRR R0, R2
ADD R2, R8, R2
SUB R2, R6, R4
BNE cl_z
LOD R2, 0x1004
LDI R9, 10
ADD R2, R9, R2
STR R2, R0, 0x1004      ; +10 分
STR R8, R0, 0x1024      ; 标记已消行
JMP cl_row              ; 同一行重新检查
cl_next:
LDI R2, 1
SUB R1, R2, R1
BLT cl_done
JMP cl_row
cl_done:
LOD R1, 0x1024
SUB R1, R0, R2
BEQ nextpiece
; ---- 有消行: 整盘重画 ----
LDI R6, 0
rd_y:
LDI R5, 0
rd_x:
LDI R2, 4
SHL R6, R2, R3
ADD R3, R5, R3
LDI R2, 0x2000
ADD R3, R2, R3
LODR R4, R3
SUB R4, R0, R2
BEQ rd_empty
LDI R13, 0x07E0
JMP rd_draw
rd_empty:
LDI R13, 0
rd_draw:
LDI R14, rd_back
JMP DRAW_CELL
rd_back:
LDI R2, 1
ADD R5, R2, R5
LDI R3, 10
SUB R5, R3, R4
BNE rd_x
ADD R6, R2, R6
LDI R3, 20
SUB R6, R3, R4
BNE rd_y
LDI R15, nextpiece
JMP DRAW_SCORE

nextpiece:
LDI R15, np_a
JMP SPAWN
np_a:
SUB R1, R0, R2
BNE game_over
LDI R2, 1
LDI R4, 0xFFE0
LDI R15, LOOP
JMP DRAWP

; ================= 游戏结束 =================
game_over:
LDI R1, 0x1E6B          ; y=30 红线
LDI R3, 42
LDI R4, 0xF800
LDI R5, 1
go_l:
DRWR R1, R4
ADD R1, R5, R1
SUB R3, R5, R3
BNE go_l
CLRK
go_wait:
READ R1
SUB R1, R0, R2
BEQ go_wait
JMP START

; ================= 子程序 =================
; BLOCK: R8=x0 R9=y0 R10=size R13=color, 返回 R14
; 破坏 R1 R7 R8 R9 R10 R11
BLOCK:
LDI R11, 8
SHL R9, R11, R9
OR R9, R8, R7           ; R7 = 行起点 YX
ADD R10, R0, R1         ; dy 计数
bk_row:
ADD R7, R0, R8
ADD R10, R0, R9         ; dx 计数
bk_px:
DRWR R8, R13
LDI R11, 1
ADD R8, R11, R8
SUB R9, R11, R9
BNE bk_px
LDI R11, 0x100
ADD R7, R11, R7
LDI R11, 1
SUB R1, R11, R1
BNE bk_row
JMPR R14

; DRAW_CELL: R5=格x R6=格y R13=color, 返回 R14 (尾调用 BLOCK)
DRAW_CELL:
LDI R7, 2
SHL R5, R7, R8
SHL R6, R7, R9
LDI R7, 108
ADD R8, R7, R8
LDI R7, 40
ADD R9, R7, R9
LDI R10, 3
JMP BLOCK

; GETMASK: PIECE,TROT -> RAM[0x100B], 返回 R15
GETMASK:
LOD R1, 0x1002
LDI R2, 2
SHL R1, R2, R1
LOD R3, 0x1008
ADD R1, R3, R1
LDI R2, 0x1100
ADD R1, R2, R1
LODR R3, R1
STR R3, R0, 0x100B
JMPR R15

; PIECE_OP: 用 TX,TY,MASK,MODE,COLOR; mode0=查碰撞(R1=1撞) 1=画 2=锁定+画
PIECE_OP:
LOD R2, 0x100B
LOD R12, 0x100E
LOD R13, 0x100F
LDI R11, 0
LDI R3, 0
po_row:
LDI R4, 0
po_col:
ADD R2, R0, R7          ; 取最高位到 NF
BLT po_hit
po_next:
LDI R7, 1
SHL R2, R7, R2
ADD R4, R7, R4
LDI R8, 4
SUB R4, R8, R9
BNE po_col
ADD R3, R7, R3
SUB R3, R8, R9
BNE po_row
ADD R11, R0, R1
JMPR R15
po_hit:
LOD R5, 0x1006
ADD R5, R4, R5          ; 格 x
LOD R6, 0x1007
ADD R6, R3, R6          ; 格 y
SUB R12, R0, R7
BNE po_notchk
ADD R5, R0, R7
BLT po_bad              ; x<0
LDI R8, 10
SUB R5, R8, R7
BLT po_xok
JMP po_bad              ; x>=10
po_xok:
LDI R8, 20
SUB R6, R8, R7
BLT po_yok
JMP po_bad              ; y>=20
po_yok:
LDI R8, 4
SHL R6, R8, R7
ADD R7, R5, R7
LDI R8, 0x2000
ADD R7, R8, R7
LODR R8, R7
SUB R8, R0, R9
BNE po_bad
JMP po_next
po_bad:
LDI R11, 1
JMP po_next
po_notchk:
LDI R8, 1
SUB R12, R8, R9
BEQ po_draw             ; mode 1
LDI R8, 4               ; mode 2: 写占用表
SHL R6, R8, R7
ADD R7, R5, R7
LDI R8, 0x2000
ADD R7, R8, R7
LDI R8, 1
STRR R8, R7
po_draw:
LDI R14, po_next
JMP DRAW_CELL

; TRY: 试探 (TX,TY,TROT) 是否碰撞, R1 = 1 撞, 返回 R15
TRY:
STR R15, R0, 0x1009
LDI R15, try_a
JMP GETMASK
try_a:
STR R0, R0, 0x100E
LDI R15, try_b
JMP PIECE_OP
try_b:
LOD R15, 0x1009
JMPR R15

; DRAWP: 对当前 (PX,PY,ROT) 执行 mode=R2, color=R4, 返回 R15
DRAWP:
STR R15, R0, 0x1009
STR R2, R0, 0x100E
STR R4, R0, 0x100F
LOD R1, 0x1000
STR R1, R0, 0x1006
LOD R1, 0x1001
STR R1, R0, 0x1007
LOD R1, 0x1003
STR R1, R0, 0x1008
LDI R15, dp_a
JMP GETMASK
dp_a:
LDI R15, dp_b
JMP PIECE_OP
dp_b:
LOD R15, 0x1009
JMPR R15

; SPAWN: 随机新方块于 (3,0), 返回 R15, R1 = 1 表示一出生就撞 (游戏结束)
SPAWN:
STR R15, R0, 0x100D
sp_rnd:
LOD R1, 0x1005
LDI R2, 2
SHL R1, R2, R3
ADD R1, R3, R1
LDI R2, 1
ADD R1, R2, R1          ; rnd = rnd*5+1
STR R1, R0, 0x1005
LDI R2, 13
SHR R1, R2, R3          ; 0..7
LDI R2, 7
SUB R3, R2, R4
BEQ sp_rnd              ; 7 无效, 重抽
STR R3, R0, 0x1002
LDI R1, 3
STR R1, R0, 0x1000
STR R1, R0, 0x1006
STR R0, R0, 0x1001
STR R0, R0, 0x1003
STR R0, R0, 0x1007
STR R0, R0, 0x1008
LDI R15, sp_a
JMP TRY
sp_a:
LOD R15, 0x100D
JMPR R15

; DRAW_SCORE: 3 位, 返回 R15
DRAW_SCORE:
STR R15, R0, 0x1025
LOD R1, 0x1004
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
LOD R12, 0x1020
LDI R2, 108
LDI R15, ds_d1
JMP DRAW_DIGIT
ds_d1:
LOD R12, 0x1021
LDI R2, 116
LDI R15, ds_d2
JMP DRAW_DIGIT
ds_d2:
LOD R12, 0x1022
LDI R2, 124
LDI R15, ds_d3
JMP DRAW_DIGIT
ds_d3:
LOD R15, 0x1025
JMPR R15

; DRAW_DIGIT: R2=起点x(像素) R12=数字, 返回 R15, y 起点 8, 每点 2x2
DRAW_DIGIT:
LDI R3, 0x1010
ADD R3, R12, R3
LODR R12, R3            ; 字形
LDI R6, 8
LDI R3, 5               ; 5 行
dd_row:
ADD R2, R0, R5
LDI R4, 3               ; 3 列
dd_col:
LDI R7, 1
SHL R12, R7, R12        ; 最高位 -> NF
LDI R13, 0xFFFF
BLT dd_pix
LDI R13, 0
dd_pix:
ADD R5, R0, R8
ADD R6, R0, R9
LDI R10, 2
LDI R14, dd_back
JMP BLOCK
dd_back:
LDI R7, 2
ADD R5, R7, R5
LDI R7, 1
SUB R4, R7, R4
BNE dd_col
LDI R7, 2
ADD R6, R7, R6
LDI R7, 1
SUB R3, R7, R3
BNE dd_row
JMPR R15

halt_trap:
JMP halt_trap
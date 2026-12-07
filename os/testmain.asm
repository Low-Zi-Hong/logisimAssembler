; 测试脚本：故意不写开头 NOP，且把子函数放在 main 前面

DRAW_DOT:
LDI R1, 0x8080      ; 屏幕正中央坐标 (128, 128)
DRWR R1, R2         ; 用 R2 指定的颜色画点
JMPR R15            ; 返回 main

main:
LDI R2, 0x07E0      ; 绿色
LDI R15, done       ; 保存返回地址
JMP DRAW_DOT        ; 调用前置子函数

done:
HLT
halt_trap:
JMP halt_trap
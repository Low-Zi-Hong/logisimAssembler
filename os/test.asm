NOP
NOP
start:
CLR
LDI R0, 0

MAIN:
jmp start

LDI R1, 0x8078
LDI R2, 0xF800
STR R2, R1, 0x0060
DRW 0x0060

LDI R3, 0x0065
LDI R4, 0x07E0
STRR R4, R3
LODR R5, R3
SUB R5, R4, R6
BNE fail_halt

LDI R1, 0x8080
LDI R15, after_call
JMP draw_sub

after_call:
LDI R1, 0x8088
LDI R2, 0x001F
STR R2, R1, 0x0061
DRW 0x0061
HLT

halt_trap:
JMP halt_trap

draw_sub:
DRWR R1, R5
JMPR R15

fail_halt:
HLT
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
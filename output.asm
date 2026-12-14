    NOP
    NOP
    LDI R0, 0
    LDI R13, 0x7FFF
    LDI R1, 65535
    STR R1, R0, 4100
    LDI R1, 63488
    STR R1, R0, 4101
    LDI R1, 2016
    STR R1, R0, 4102
    LDI R1, 31
    STR R1, R0, 4103
    LDI R15, __program_end
    JMP main
__program_end:
    HLT
halt_trap:
    JMP halt_trap
draw_box:
    LDI R14, 1
    SUB R13, R14, R13
    STRR R15, R13
    LDI R1, 0
    STR R1, R0, 4107
__while_start_1:
    LOD R1, 4107
    LDI R2, 8
    SUB R1, R2, R14
    BLT __cmp_true_3
    LDI R1, 0
    JMP __cmp_end_4
__cmp_true_3:
    LDI R1, 1
__cmp_end_4:
    SUB R1, R0, R14
    BEQ __while_end_2
    LOD R1, 4105
    LOD R2, 4107
    ADD R1, R2, R1
    LDI R2, 255
    NOT R1, R1
    NOT R2, R2
    OR R1, R2, R1
    NOT R1, R1
    LDI R2, 8
    SAL R1, R2, R1
    STR R1, R0, 4108
    LDI R1, 0
    STR R1, R0, 4109
__while_start_5:
    LOD R1, 4109
    LDI R2, 8
    SUB R1, R2, R14
    BLT __cmp_true_7
    LDI R1, 0
    JMP __cmp_end_8
__cmp_true_7:
    LDI R1, 1
__cmp_end_8:
    SUB R1, R0, R14
    BEQ __while_end_6
    LOD R1, 4108
    LOD R2, 4104
    LOD R3, 4109
    ADD R2, R3, R2
    LDI R3, 255
    NOT R2, R2
    NOT R3, R3
    OR R2, R3, R2
    NOT R2, R2
    OR R1, R2, R1
    LOD R2, 4106
    DRWR R1, R2
    LOD R1, 4109
    LDI R2, 1
    ADD R1, R2, R1
    STR R1, R0, 4109
    JMP __while_start_5
__while_end_6:
    LOD R1, 4107
    LDI R2, 1
    ADD R1, R2, R1
    STR R1, R0, 4107
    JMP __while_start_1
__while_end_2:
    JMP __func_end_draw_box_0
__func_end_draw_box_0:
    LODR R15, R13
    LDI R14, 1
    ADD R13, R14, R13
    JMPR R15
clamp_pos:
    LDI R14, 1
    SUB R13, R14, R13
    STRR R15, R13
    LOD R1, 4107
    LDI R2, 0
    SUB R1, R2, R14
    BLT __cmp_true_12
    LDI R1, 0
    JMP __cmp_end_13
__cmp_true_12:
    LDI R1, 1
__cmp_end_13:
    SUB R1, R0, R14
    BEQ __if_else_10
    LDI R1, 0
    JMP __func_end_clamp_pos_9
    JMP __if_end_11
__if_else_10:
    LOD R1, 4107
    LDI R2, 240
    SUB R2, R1, R14
    BLT __cmp_true_16
    LDI R1, 0
    JMP __cmp_end_17
__cmp_true_16:
    LDI R1, 1
__cmp_end_17:
    SUB R1, R0, R14
    BEQ __if_else_14
    LDI R1, 240
    JMP __func_end_clamp_pos_9
__if_else_14:
__if_end_11:
    LOD R1, 4107
    JMP __func_end_clamp_pos_9
__func_end_clamp_pos_9:
    LODR R15, R13
    LDI R14, 1
    ADD R13, R14, R13
    JMPR R15
main:
    LDI R14, 1
    SUB R13, R14, R13
    STRR R15, R13
    LDI R1, 120
    STR R1, R0, 4108
    LDI R1, 120
    STR R1, R0, 4109
    LDI R1, 0
    STR R1, R0, 4110
    LDI R1, 0
    STR R1, R0, 4111
    LDI R1, 1
    STR R1, R0, 4112
    LDI R1, 0
    STR R1, R0, 4113
    CLRK
    CLR
__while_start_19:
    LOD R1, 4111
    LDI R2, 4
    SUB R1, R2, R14
    BLT __cmp_true_21
    LDI R1, 0
    JMP __cmp_end_22
__cmp_true_21:
    LDI R1, 1
__cmp_end_22:
    SUB R1, R0, R14
    BEQ __while_end_20
    LDI R1, 16
    LOD R2, 4111
    LDI R3, 4
    SAL R2, R3, R2
    ADD R1, R2, R1
    STR R1, R0, 4104
    LDI R1, 16
    STR R1, R0, 4105
    LOD R1, 4111
    LDI R14, 4100
    ADD R14, R1, R14
    LODR R1, R14
    STR R1, R0, 4106
    LDI R15, __ret_draw_box_23
    JMP draw_box
__ret_draw_box_23:
    LOD R1, 4111
    LDI R2, 1
    ADD R1, R2, R1
    STR R1, R0, 4111
    JMP __while_start_19
__while_end_20:
    LOD R1, 4108
    STR R1, R0, 4104
    LOD R1, 4109
    STR R1, R0, 4105
    LOD R1, 4110
    LDI R14, 4100
    ADD R14, R1, R14
    LODR R1, R14
    STR R1, R0, 4106
    LDI R15, __ret_draw_box_24
    JMP draw_box
__ret_draw_box_24:
__while_start_25:
    LOD R1, 4112
    LDI R2, 1
    SUB R1, R2, R14
    BEQ __cmp_true_27
    LDI R1, 0
    JMP __cmp_end_28
__cmp_true_27:
    LDI R1, 1
__cmp_end_28:
    SUB R1, R0, R14
    BEQ __while_end_26
    READ R1
    STR R1, R0, 4113
    LOD R1, 4113
    LDI R2, 0
    SUB R1, R2, R14
    BNE __cmp_true_31
    LDI R1, 0
    JMP __cmp_end_32
__cmp_true_31:
    LDI R1, 1
__cmp_end_32:
    SUB R1, R0, R14
    BEQ __if_else_29
    LOD R1, 4113
    LDI R2, 113
    SUB R1, R2, R14
    BEQ __cmp_true_35
    LDI R1, 0
    JMP __cmp_end_36
__cmp_true_35:
    LDI R1, 1
__cmp_end_36:
    SUB R1, R0, R14
    BEQ __if_else_33
    LDI R1, 0
    STR R1, R0, 4112
    JMP __if_end_34
__if_else_33:
    LOD R1, 4113
    LDI R2, 32
    SUB R1, R2, R14
    BEQ __cmp_true_39
    LDI R1, 0
    JMP __cmp_end_40
__cmp_true_39:
    LDI R1, 1
__cmp_end_40:
    SUB R1, R0, R14
    BEQ __if_else_37
    CLR
    LOD R1, 4108
    STR R1, R0, 4104
    LOD R1, 4109
    STR R1, R0, 4105
    LOD R1, 4110
    LDI R14, 4100
    ADD R14, R1, R14
    LODR R1, R14
    STR R1, R0, 4106
    LDI R15, __ret_draw_box_41
    JMP draw_box
__ret_draw_box_41:
    JMP __if_end_38
__if_else_37:
    LOD R1, 4113
    LDI R2, 99
    SUB R1, R2, R14
    BEQ __cmp_true_44
    LDI R1, 0
    JMP __cmp_end_45
__cmp_true_44:
    LDI R1, 1
__cmp_end_45:
    SUB R1, R0, R14
    BEQ __if_else_42
    LOD R1, 4110
    LDI R2, 1
    ADD R1, R2, R1
    STR R1, R0, 4110
    LOD R1, 4110
    LDI R2, 4
    SUB R1, R2, R14
    BEQ __cmp_true_48
    LDI R1, 0
    JMP __cmp_end_49
__cmp_true_48:
    LDI R1, 1
__cmp_end_49:
    SUB R1, R0, R14
    BEQ __if_else_46
    LDI R1, 0
    STR R1, R0, 4110
__if_else_46:
    LOD R1, 4108
    STR R1, R0, 4104
    LOD R1, 4109
    STR R1, R0, 4105
    LOD R1, 4110
    LDI R14, 4100
    ADD R14, R1, R14
    LODR R1, R14
    STR R1, R0, 4106
    LDI R15, __ret_draw_box_50
    JMP draw_box
__ret_draw_box_50:
    JMP __if_end_43
__if_else_42:
    LOD R1, 4108
    STR R1, R0, 4104
    LOD R1, 4109
    STR R1, R0, 4105
    LDI R1, 0
    STR R1, R0, 4106
    LDI R15, __ret_draw_box_51
    JMP draw_box
__ret_draw_box_51:
    LOD R1, 4113
    LDI R2, 119
    SUB R1, R2, R14
    BEQ __cmp_true_54
    LDI R1, 0
    JMP __cmp_end_55
__cmp_true_54:
    LDI R1, 1
__cmp_end_55:
    SUB R1, R0, R14
    BEQ __if_else_52
    LOD R1, 4109
    LDI R2, 8
    SUB R1, R2, R1
    STR R1, R0, 4109
    JMP __if_end_53
__if_else_52:
    LOD R1, 4113
    LDI R2, 115
    SUB R1, R2, R14
    BEQ __cmp_true_58
    LDI R1, 0
    JMP __cmp_end_59
__cmp_true_58:
    LDI R1, 1
__cmp_end_59:
    SUB R1, R0, R14
    BEQ __if_else_56
    LOD R1, 4109
    LDI R2, 8
    ADD R1, R2, R1
    STR R1, R0, 4109
    JMP __if_end_57
__if_else_56:
    LOD R1, 4113
    LDI R2, 97
    SUB R1, R2, R14
    BEQ __cmp_true_62
    LDI R1, 0
    JMP __cmp_end_63
__cmp_true_62:
    LDI R1, 1
__cmp_end_63:
    SUB R1, R0, R14
    BEQ __if_else_60
    LOD R1, 4108
    LDI R2, 8
    SUB R1, R2, R1
    STR R1, R0, 4108
    JMP __if_end_61
__if_else_60:
    LOD R1, 4113
    LDI R2, 100
    SUB R1, R2, R14
    BEQ __cmp_true_66
    LDI R1, 0
    JMP __cmp_end_67
__cmp_true_66:
    LDI R1, 1
__cmp_end_67:
    SUB R1, R0, R14
    BEQ __if_else_64
    LOD R1, 4108
    LDI R2, 8
    ADD R1, R2, R1
    STR R1, R0, 4108
__if_else_64:
__if_end_61:
__if_end_57:
__if_end_53:
    LOD R1, 4108
    STR R1, R0, 4107
    LDI R15, __ret_clamp_pos_68
    JMP clamp_pos
__ret_clamp_pos_68:
    STR R1, R0, 4108
    LOD R1, 4109
    STR R1, R0, 4107
    LDI R15, __ret_clamp_pos_69
    JMP clamp_pos
__ret_clamp_pos_69:
    STR R1, R0, 4109
    LOD R1, 4108
    STR R1, R0, 4104
    LOD R1, 4109
    STR R1, R0, 4105
    LOD R1, 4110
    LDI R14, 4100
    ADD R14, R1, R14
    LODR R1, R14
    STR R1, R0, 4106
    LDI R15, __ret_draw_box_70
    JMP draw_box
__ret_draw_box_70:
__if_end_43:
__if_end_38:
__if_end_34:
__if_else_29:
    JMP __while_start_25
__while_end_26:
    LDI R1, 0
    JMP __func_end_main_18
__func_end_main_18:
    LODR R15, R13
    LDI R14, 1
    ADD R13, R14, R13
    JMPR R15

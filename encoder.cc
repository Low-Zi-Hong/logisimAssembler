#include "encoder.h"

#define CAST(x) static_cast<uint32_t>(std::stoi(x,nullptr,0))

int encode(std::vector<Instruction>* InstructionList, std::vector<uint32_t> * machineCode){
    
    int lastPC = InstructionList->at(InstructionList->size() - 1).address;
    machineCode->resize(lastPC+1);

    for (Instruction inst : *InstructionList){
        uint32_t* currentCode = &(machineCode->at(inst.address));
        *currentCode |= static_cast<uint32_t>(inst.code) << 3 * 8;

        switch (inst.format) {
            case OpFormat::NONE :        // 0 参数: NOP, HLT, CLR, CLRK
                if (inst.code == Opcode::HLT) *currentCode != 0xFFFFFFFF;
                break;
            case OpFormat::REG3 :        // 3 参数: ADD/SUB/OR/XOR/SHL/SHR/ROL/ROR/SAL/SAR Ra, Rb, Rc
                *currentCode |= CAST(inst.v_rand[2]) << 8 + 4;
            case OpFormat::REG2 :        // 2 参数: NOT Ra, Rc | LODR Rd, R_addr | DRWR Ra, Rb
                if (inst.code == Opcode::NOT) *currentCode |= CAST(inst.v_rand[1]) << 8 + 4;
                else *currentCode |= CAST(inst.v_rand[1]) << (2 * 8);
            case OpFormat::REG1 :        // 1 参数: READ Ra
                *currentCode |= CAST(inst.v_rand[0]) << (2 * 8) + 4;
                break;
                
            case OpFormat::IMM16 :       // 1 参数: JMP/BEQ/BNE/BLT/DRW addr16
                *currentCode |= CAST(inst.v_rand[0]);
                break;
            case OpFormat::REG_IMM16 :   // 2 参数: LDI Rd, imm16 | LOD Rd, addr16
                *currentCode |= CAST(inst.v_rand[0]) << (2 * 8) + 4;
                *currentCode |= CAST(inst.v_rand[1]);
                break;
            case OpFormat::REG2_IMM16 :  // 3 参数: STR Rs1, Rs2, addr16
                *currentCode |= CAST(inst.v_rand[0]) << (2 * 8) + 4;
                *currentCode |= CAST(inst.v_rand[1]) << (2 * 8);
                *currentCode |= CAST(inst.v_rand[2]);
                break;
            case OpFormat::DIRECTIVE :
                if (inst.code == Opcode::DIR_WORD) {
                    * currentCode &= 0;
                    * currentCode |= CAST(inst.v_rand[0]);
                }
                break;
            
            default:
                std::cerr << "cannot encode oprand " << static_cast<int>(inst.format) << "for command : ";
                inst.print();
                return 1;
                break;
        }

    }


    return 0;
}
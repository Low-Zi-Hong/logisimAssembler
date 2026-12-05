#include "encoder.h"

uint32_t castOperand(const std::string& s, const Instruction& inst) {
    try {
        return static_cast<uint32_t>(std::stoi(s, nullptr, 0));
    } catch (...) {
        std::cerr << "Failed to parse operand [" << s << "] in instruction: ";
        const_cast<Instruction&>(inst).print();
        throw;
    }
}

int encode(std::vector<Instruction>* InstructionList, std::vector<uint32_t> * machineCode){
    
    int lastPC = InstructionList->at(InstructionList->size() - 1).address;
    machineCode->assign(lastPC + 1, 0);

    for (Instruction inst : *InstructionList){
        uint32_t* currentCode = &(machineCode->at(inst.address));
        *currentCode |= static_cast<uint32_t>(inst.code) << 3 * 8;

        switch (inst.format) {
            case OpFormat::NONE :        // 0 参数: NOP, HLT, CLR, CLRK
                if (inst.code == Opcode::HLT) *currentCode |= 0xFFFFFFFF;
                break;
            case OpFormat::REG3 :        // 3 参数: ADD/SUB/OR/XOR/SHL/SHR/ROL/ROR/SAL/SAR Ra, Rb, Rc
                *currentCode |= castOperand(inst.v_rand[2], inst) << 8 + 4;
            case OpFormat::REG2 :        // 2 参数: NOT Ra, Rc | LODR Rd, R_addr | DRWR Ra, Rb
                if (inst.code == Opcode::NOT) *currentCode |= castOperand(inst.v_rand[1], inst) << 8 + 4;
                else *currentCode |= castOperand(inst.v_rand[1], inst) << (2 * 8);
            case OpFormat::REG1 :        // 1 参数: READ Ra
                *currentCode |= castOperand(inst.v_rand[0], inst) << (2 * 8) + 4;
                break;
                
            case OpFormat::IMM16 :       // 1 参数: JMP/BEQ/BNE/BLT/DRW addr16
                *currentCode |= castOperand(inst.v_rand[0], inst);
                break;
            case OpFormat::REG_IMM16 :   // 2 参数: LDI Rd, imm16 | LOD Rd, addr16
                *currentCode |= castOperand(inst.v_rand[0], inst) << (2 * 8) + 4;
                *currentCode |= castOperand(inst.v_rand[1], inst);
                break;
            case OpFormat::REG2_IMM16 :  // 3 参数: STR Rs1, Rs2, addr16
                *currentCode |= castOperand(inst.v_rand[0], inst) << (2 * 8) + 4;
                *currentCode |= castOperand(inst.v_rand[1], inst) << (2 * 8);
                *currentCode |= castOperand(inst.v_rand[2], inst);
                break;
            case OpFormat::DIRECTIVE :
                if (inst.code == Opcode::DIR_WORD) {
                    * currentCode &= 0;
                    * currentCode |= castOperand(inst.v_rand[0], inst);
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
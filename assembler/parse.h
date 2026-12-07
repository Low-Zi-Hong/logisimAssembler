#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <iostream>
#include <algorithm>
#include <unordered_map>

#include "load.h"

enum class Opcode : uint8_t {
    NOP  = 0x00,
    ADD  = 0x10,
    SUB  = 0x11,
    OR   = 0x12,
    XOR  = 0x13,
    NOT  = 0x14,
    SHL  = 0x15,
    SHR  = 0x16,
    ROL  = 0x17,
    ROR  = 0x18,
    SAL  = 0x19,
    SAR  = 0x1A,
    LDI  = 0x20,
    LOD  = 0x30,
    STR  = 0x31,
    LODR = 0x32,
    STRR = 0x33,
    JMP  = 0x40,
    BEQ  = 0x41,
    BNE  = 0x42,
    BLT  = 0x43,
    JMPR = 0x44,
    DRW  = 0x50,
    DRWR = 0x51,
    CLR  = 0x52,
    READ = 0x60,
    CLRK = 0x61,
    HLT  = 0xFF,

    // 汇编伪指令（不占真实 CPU Opcode，仅用于内部标识）
    DIR_ORG  = 0xFE,
    DIR_WORD = 0xFD,

    LABEL = 0x99,
};

enum class OpFormat {
    NONE,        // 0 参数: NOP, HLT, CLR, CLRK
    REG1,        // 1 参数: READ Ra
    REG2,        // 2 参数: NOT Ra, Rc | LODR Rd, R_addr | DRWR Ra, Rb
    REG3,        // 3 参数: ADD/SUB/OR/XOR/SHL/SHR/ROL/ROR/SAL/SAR Ra, Rb, Rc
    IMM16,       // 1 参数: JMP/BEQ/BNE/BLT/DRW addr16
    REG_IMM16,   // 2 参数: LDI Rd, imm16 | LOD Rd, addr16
    REG2_IMM16,  // 3 参数: STR Rs1, Rs2, addr16
    DIRECTIVE,   // 伪指令: .ORG, .WORD
    LABEL,       // 1 command for label
};

struct Instruction {
  Opcode code;
  OpFormat format;
  uint8_t expectedOprabds;

  std::vector<std::string> v_rand;

  int address;

  void print() {
    std::cout << std::hex << address << " : " <<  static_cast<int>(code) << std::dec << " ";
    for (std::string rand : v_rand) {
        std::cout << rand << " ";
    }
    std::cout << "\n";
  }
};

// ISA -> Instruction Set Architecture
const std::unordered_map<std::string, Instruction> ISA_TABLE = {
    {"NOP",   {Opcode::NOP,      OpFormat::NONE,       0, {}, -1}},
    {"HLT",   {Opcode::HLT,      OpFormat::NONE,       0, {}, -1}},
    {"CLR",   {Opcode::CLR,      OpFormat::NONE,       0, {}, -1}},
    {"CLRK",  {Opcode::CLRK,     OpFormat::NONE,       0, {}, -1}},
    {"READ",  {Opcode::READ,     OpFormat::REG1,       1, {}, -1}},
    {"NOT",   {Opcode::NOT,      OpFormat::REG2,       2, {}, -1}},
    {"LODR",  {Opcode::LODR,     OpFormat::REG2,       2, {}, -1}},
    {"STRR",  {Opcode::STRR,     OpFormat::REG2,       2, {}, -1}},
    {"DRWR",  {Opcode::DRWR,     OpFormat::REG2,       2, {}, -1}},
    {"ADD",   {Opcode::ADD,      OpFormat::REG3,       3, {}, -1}},
    {"SUB",   {Opcode::SUB,      OpFormat::REG3,       3, {}, -1}},
    {"OR",    {Opcode::OR,       OpFormat::REG3,       3, {}, -1}},
    {"XOR",   {Opcode::XOR,      OpFormat::REG3,       3, {}, -1}},
    {"SHL",   {Opcode::SHL,      OpFormat::REG3,       3, {}, -1}},
    {"SHR",   {Opcode::SHR,      OpFormat::REG3,       3, {}, -1}},
    {"ROL",   {Opcode::ROL,      OpFormat::REG3,       3, {}, -1}},
    {"ROR",   {Opcode::ROR,      OpFormat::REG3,       3, {}, -1}},
    {"SAL",   {Opcode::SAL,      OpFormat::REG3,       3, {}, -1}},
    {"SAR",   {Opcode::SAR,      OpFormat::REG3,       3, {}, -1}},
    {"JMP",   {Opcode::JMP,      OpFormat::IMM16,      1, {}, -1}},
    {"BEQ",   {Opcode::BEQ,      OpFormat::IMM16,      1, {}, -1}},
    {"BNE",   {Opcode::BNE,      OpFormat::IMM16,      1, {}, -1}},
    {"BLT",   {Opcode::BLT,      OpFormat::IMM16,      1, {}, -1}},
    {"JMPR",  {Opcode::JMPR,     OpFormat::REG1,       1, {}, -1}},
    {"DRW",   {Opcode::DRW,      OpFormat::IMM16,      1, {}, -1}},
    {"LDI",   {Opcode::LDI,      OpFormat::REG_IMM16,  2, {}, -1}},
    {"LOD",   {Opcode::LOD,      OpFormat::REG_IMM16,  2, {}, -1}},
    {"STR",   {Opcode::STR,      OpFormat::REG2_IMM16, 3, {}, -1}},
    {".ORG",  {Opcode::DIR_ORG,  OpFormat::DIRECTIVE,  1, {}, -1}},
    {".WORD", {Opcode::DIR_WORD, OpFormat::DIRECTIVE,  1, {}, -1}},
    {"LABEL", {Opcode::LABEL,    OpFormat::LABEL,      1, {}, -1}}
};

enum class Register : uint8_t {
    R0  = 0x00,
    R1  = 0x01,
    R2  = 0x02,
    R3  = 0x03,
    R4  = 0x04,
    R5  = 0x05,
    R6  = 0x06,
    R7  = 0x07,
    R8  = 0x08,
    R9  = 0x09,
    R10 = 0x0A,
    R11 = 0x0B,
    R12 = 0x0C,
    R13 = 0x0D,
    R14 = 0x0E,
    R15 = 0x0F
};

const std::unordered_map<std::string, Register> REG_TABLE = {
    {"R0",  Register::R0},  {"R1",  Register::R1},
    {"R2",  Register::R2},  {"R3",  Register::R3},
    {"R4",  Register::R4},  {"R5",  Register::R5},
    {"R6",  Register::R6},  {"R7",  Register::R7},
    {"R8",  Register::R8},  {"R9",  Register::R9},
    {"R10", Register::R10}, {"R11", Register::R11},
    {"R12", Register::R12}, {"R13", Register::R13},
    {"R14", Register::R14}, {"R15", Register::R15}
};



int parseInstruction(file* rawFile, std::vector<Instruction> * InstructionList, int *);
int extractOprand(std::vector<Instruction> * InstructionList, int *);
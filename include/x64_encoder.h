#ifndef X64_ENCODER_H
#define X64_ENCODER_H

#include <cstdint>
#include <vector>
#include <array>
#include <functional>
#include "riscv_decoder.h"

namespace riscv_to_x64 {

namespace X64Reg {
    constexpr uint32_t RAX = 0;
    constexpr uint32_t RCX = 1;
    constexpr uint32_t RDX = 2;
    constexpr uint32_t RBX = 3;
    constexpr uint32_t RSP = 4;
    constexpr uint32_t RBP = 5;
    constexpr uint32_t RSI = 6;
    constexpr uint32_t RDI = 7;
    constexpr uint32_t RIP = 5;
    constexpr uint32_t R8  = 8;
    constexpr uint32_t R9  = 9;
    constexpr uint32_t R10 = 10;
    constexpr uint32_t R11 = 11;
    constexpr uint32_t R12 = 12;
    constexpr uint32_t R13 = 13;
    constexpr uint32_t R14 = 14;
    constexpr uint32_t R15 = 15;
    
    constexpr uint32_t XMM0  = 0;
    constexpr uint32_t XMM1  = 1;
    constexpr uint32_t XMM2  = 2;
    constexpr uint32_t XMM3  = 3;
    constexpr uint32_t XMM4  = 4;
    constexpr uint32_t XMM5  = 5;
    constexpr uint32_t XMM6  = 6;
    constexpr uint32_t XMM7  = 7;
    constexpr uint32_t XMM8  = 8;
    constexpr uint32_t XMM9  = 9;
    constexpr uint32_t XMM10 = 10;
    constexpr uint32_t XMM11 = 11;
    constexpr uint32_t XMM12 = 12;
    constexpr uint32_t XMM13 = 13;
    constexpr uint32_t XMM14 = 14;
    constexpr uint32_t XMM15 = 15;
}

namespace X64Opcode {
    constexpr uint8_t ADD_Rm_R = 0x01;
    constexpr uint8_t ADD_R_Rm = 0x03;
    constexpr uint8_t ADD_R_I8 = 0x83;
    constexpr uint8_t ADD_R_I32 = 0x81;
    
    constexpr uint8_t SUB_Rm_R = 0x29;
    constexpr uint8_t SUB_R_Rm = 0x2B;
    constexpr uint8_t SUB_R_I8 = 0x83;
    constexpr uint8_t SUB_R_I32 = 0x81;
    
    constexpr uint8_t AND_Rm_R = 0x21;
    constexpr uint8_t AND_R_Rm = 0x23;
    constexpr uint8_t AND_R_I8 = 0x83;
    constexpr uint8_t AND_R_I32 = 0x81;
    
    constexpr uint8_t OR_Rm_R = 0x09;
    constexpr uint8_t OR_R_Rm = 0x0B;
    constexpr uint8_t OR_R_I8 = 0x83;
    constexpr uint8_t OR_R_I32 = 0x81;
    
    constexpr uint8_t XOR_Rm_R = 0x31;
    constexpr uint8_t XOR_R_Rm = 0x33;
    constexpr uint8_t XOR_R_I8 = 0x83;
    constexpr uint8_t XOR_R_I32 = 0x81;
    
    constexpr uint8_t CMP_Rm_R = 0x39;
    constexpr uint8_t CMP_R_Rm = 0x3B;
    constexpr uint8_t CMP_I8 = 0x83;
    constexpr uint8_t CMP_I32 = 0x81;
    
    constexpr uint8_t MOV_R_Rm = 0x8B;
    constexpr uint8_t MOV_Rm_R = 0x89;
    constexpr uint8_t MOV_R_I32 = 0xC7;
    constexpr uint8_t MOV_R64_I64 = 0xB8;
    
    constexpr uint8_t SHL_R_I8 = 0xC1;
    constexpr uint8_t SHR_R_I8 = 0xC1;
    constexpr uint8_t SAR_R_I8 = 0xC1;
    
    constexpr uint8_t IMUL_R_Rm = 0x0F;
    constexpr uint8_t IMUL_R_R_I = 0x69;
    constexpr uint8_t IMUL_R_R_I8 = 0x6B;
    
    constexpr uint8_t IDIV_Rm = 0xF7;
    constexpr uint8_t DIV_Rm = 0xF7;
    
    constexpr uint8_t CDQ = 0x99;
    constexpr uint8_t CQO = 0x99;
    
    constexpr uint8_t JMP_REL32 = 0xE9;
    constexpr uint8_t JMP_REL8 = 0xEB;
    constexpr uint8_t CALL_REL32 = 0xE8;
    
    constexpr uint8_t RET = 0xC3;
    constexpr uint8_t NOP = 0x90;
    
    constexpr uint8_t PUSH_R = 0x50;
    constexpr uint8_t POP_R = 0x58;
    
    constexpr uint8_t LEA_R_M = 0x8D;
    
    constexpr uint8_t MOVZX_R_Rm8 = 0x0F;
    constexpr uint8_t MOVZX_R_Rm16 = 0x0F;
    constexpr uint8_t MOVSX_R_Rm8 = 0x0F;
    constexpr uint8_t MOVSX_R_Rm16 = 0x0F;
    constexpr uint8_t MOVSXD_R_Rm32 = 0x63;
    
    constexpr uint8_t JCC_REL8_O   = 0x70;
    constexpr uint8_t JCC_REL8_NO  = 0x71;
    constexpr uint8_t JCC_REL8_B   = 0x72;
    constexpr uint8_t JCC_REL8_NB  = 0x73;
    constexpr uint8_t JCC_REL8_E   = 0x74;
    constexpr uint8_t JCC_REL8_NE  = 0x75;
    constexpr uint8_t JCC_REL8_BE  = 0x76;
    constexpr uint8_t JCC_REL8_A   = 0x77;
    constexpr uint8_t JCC_REL8_S   = 0x78;
    constexpr uint8_t JCC_REL8_NS  = 0x79;
    constexpr uint8_t JCC_REL8_L   = 0x7C;
    constexpr uint8_t JCC_REL8_GE  = 0x7D;
    constexpr uint8_t JCC_REL8_LE  = 0x7E;
    constexpr uint8_t JCC_REL8_G   = 0x7F;
    
    constexpr uint8_t SETCC_O  = 0x90;
    constexpr uint8_t SETCC_NO = 0x91;
    constexpr uint8_t SETCC_B  = 0x92;
    constexpr uint8_t SETCC_NB = 0x93;
    constexpr uint8_t SETCC_E  = 0x94;
    constexpr uint8_t SETCC_NE = 0x95;
    constexpr uint8_t SETCC_BE = 0x96;
    constexpr uint8_t SETCC_A  = 0x97;
    constexpr uint8_t SETCC_S  = 0x98;
    constexpr uint8_t SETCC_NS = 0x99;
    constexpr uint8_t SETCC_L  = 0x9C;
    constexpr uint8_t SETCC_GE = 0x9D;
    constexpr uint8_t SETCC_LE = 0x9E;
    constexpr uint8_t SETCC_G  = 0x9F;
    
    constexpr uint8_t TEST_R_Rm = 0x85;
    constexpr uint8_t TEST_I8 = 0xF6;
    constexpr uint8_t TEST_I32 = 0xF7;
    
    constexpr uint8_t XCHG_R_Rm = 0x87;
    
    constexpr uint8_t LOCK_PREFIX = 0xF0;
    constexpr uint8_t CMPXCHG_Rm_R = 0x0F;
    
    constexpr uint8_t MOVSD_XMM_XMM = 0x0F;
    constexpr uint8_t ADDSD_XMM_XMM = 0x0F;
    constexpr uint8_t SUBSD_XMM_XMM = 0x0F;
    constexpr uint8_t MULSD_XMM_XMM = 0x0F;
    constexpr uint8_t DIVSD_XMM_XMM = 0x0F;
    
    constexpr uint8_t ADDSS_XMM_XMM = 0x0F;
    constexpr uint8_t SUBSS_XMM_XMM = 0x0F;
    constexpr uint8_t MULSS_XMM_XMM = 0x0F;
    constexpr uint8_t DIVSS_XMM_XMM = 0x0F;
    
    constexpr uint8_t CVTSI2SD_XMM_R = 0x0F;
    constexpr uint8_t CVTTSD2SI_R_XMM = 0x0F;
    constexpr uint8_t CVTSI2SS_XMM_R = 0x0F;
    constexpr uint8_t CVTTSS2SI_R_XMM = 0x0F;
    
    constexpr uint8_t UCOMISD_XMM_XMM = 0x0F;
    constexpr uint8_t UCOMISS_XMM_XMM = 0x0F;
}

struct X64Instruction {
    std::vector<uint8_t> bytes;
    int64_t branch_offset;
    bool is_branch;
    bool is_call;
    uint32_t branch_source_offset;
};

class X64Encoder {
public:
    X64Encoder();
    ~X64Encoder();
    
    std::vector<X64Instruction> encode(const RiscvInstruction& riscv_inst);
    
    void setRegisterMapping(const std::array<uint32_t, 32>& mapping);
    void setStackPointer(uint32_t sp_reg);
    
private:
    class Impl;
    Impl* pImpl;
};

}
#endif

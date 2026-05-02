#ifndef RISCV_DECODER_H
#define RISCV_DECODER_H

#include <cstdint>
#include <string>
#include <unordered_map>

namespace riscv_to_x64 {

enum class InstructionType {
    R_TYPE,
    I_TYPE,
    S_TYPE,
    B_TYPE,
    U_TYPE,
    J_TYPE,
    UNKNOWN
};

enum class ExtensionType {
    RV64I,
    RV64M,
    RV64A,
    RV64F,
    RV64D,
    RV64C,
    UNKNOWN
};

struct RiscvInstruction {
    uint32_t raw;
    uint32_t opcode;
    uint32_t rd;
    uint32_t funct3;
    uint32_t rs1;
    uint32_t rs2;
    uint32_t funct7;
    uint32_t funct5;
    int32_t imm;
    int64_t imm64;
    uint32_t csr;
    uint32_t aq;
    uint32_t rl;
    InstructionType type;
    ExtensionType extension;
    std::string mnemonic;
    bool valid;
    bool is_64bit;
    bool is_compressed;
};

namespace Opcodes {
    constexpr uint32_t LUI    = 0x37;
    constexpr uint32_t AUIPC  = 0x17;
    constexpr uint32_t JAL    = 0x6F;
    constexpr uint32_t JALR   = 0x67;
    constexpr uint32_t BRANCH = 0x63;
    constexpr uint32_t LOAD   = 0x03;
    constexpr uint32_t STORE  = 0x23;
    constexpr uint32_t IMM    = 0x13;
    constexpr uint32_t IMM_W  = 0x1B;
    constexpr uint32_t REG    = 0x33;
    constexpr uint32_t REG_W  = 0x3B;
    constexpr uint32_t SYSTEM = 0x73;
    constexpr uint32_t FENCE  = 0x0F;
    constexpr uint32_t AMO    = 0x2F;
    constexpr uint32_t LOAD_FP = 0x07;
    constexpr uint32_t STORE_FP = 0x27;
    constexpr uint32_t MADD   = 0x43;
    constexpr uint32_t MSUB   = 0x47;
    constexpr uint32_t NMSUB  = 0x4B;
    constexpr uint32_t NMADD  = 0x4F;
    constexpr uint32_t FP     = 0x53;
}

namespace Funct3 {
    constexpr uint32_t ADD_SUB_MUL = 0x0;
    constexpr uint32_t SLL_MULH    = 0x1;
    constexpr uint32_t SLT_MULHSU  = 0x2;
    constexpr uint32_t SLTU_MULHU  = 0x3;
    constexpr uint32_t XOR_DIV     = 0x4;
    constexpr uint32_t SRL_SRA_DIVU = 0x5;
    constexpr uint32_t OR_REM      = 0x6;
    constexpr uint32_t AND_REMU    = 0x7;
    
    constexpr uint32_t BEQ  = 0x0;
    constexpr uint32_t BNE  = 0x1;
    constexpr uint32_t BLT  = 0x4;
    constexpr uint32_t BGE  = 0x5;
    constexpr uint32_t BLTU = 0x6;
    constexpr uint32_t BGEU = 0x7;
    
    constexpr uint32_t LB  = 0x0;
    constexpr uint32_t LH  = 0x1;
    constexpr uint32_t LW  = 0x2;
    constexpr uint32_t LD  = 0x3;
    constexpr uint32_t LBU = 0x4;
    constexpr uint32_t LHU = 0x5;
    constexpr uint32_t LWU = 0x6;
    
    constexpr uint32_t SB = 0x0;
    constexpr uint32_t SH = 0x1;
    constexpr uint32_t SW = 0x2;
    constexpr uint32_t SD = 0x3;
    
    constexpr uint32_t LR_W     = 0x2;
    constexpr uint32_t SC_W     = 0x2;
    constexpr uint32_t AMOSWAP_W = 0x0;
    constexpr uint32_t AMOADD_W  = 0x0;
    constexpr uint32_t AMOXOR_W  = 0x0;
    constexpr uint32_t AMOAND_W  = 0x0;
    constexpr uint32_t AMOOR_W   = 0x0;
    constexpr uint32_t AMOMIN_W  = 0x0;
    constexpr uint32_t AMOMAX_W  = 0x0;
    constexpr uint32_t AMOMINU_W = 0x0;
    constexpr uint32_t AMOMAXU_W = 0x0;
    
    constexpr uint32_t LR_D     = 0x3;
    constexpr uint32_t SC_D     = 0x3;
    
    constexpr uint32_t FADD_S  = 0x0;
    constexpr uint32_t FSUB_S  = 0x0;
    constexpr uint32_t FMUL_S  = 0x0;
    constexpr uint32_t FDIV_S  = 0x0;
    constexpr uint32_t FSQRT_S = 0x0;
    constexpr uint32_t FSGNJ_S = 0x0;
    constexpr uint32_t FMIN_S  = 0x0;
    constexpr uint32_t FMAX_S  = 0x0;
    constexpr uint32_t FCVT_W_S = 0x0;
    constexpr uint32_t FMV_X_S = 0x0;
    constexpr uint32_t FEQ_S   = 0x0;
    constexpr uint32_t FLT_S   = 0x0;
    constexpr uint32_t FLE_S   = 0x0;
    constexpr uint32_t FCLASS_S = 0x0;
    constexpr uint32_t FCVT_S_W = 0x0;
    constexpr uint32_t FMV_W_X = 0x0;
}

namespace Funct7 {
    constexpr uint32_t ADD   = 0x00;
    constexpr uint32_t SUB   = 0x20;
    constexpr uint32_t SLL   = 0x00;
    constexpr uint32_t SRL   = 0x00;
    constexpr uint32_t SRA   = 0x20;
    constexpr uint32_t MUL   = 0x01;
    constexpr uint32_t MULH  = 0x01;
    constexpr uint32_t MULHSU = 0x01;
    constexpr uint32_t MULHU = 0x01;
    constexpr uint32_t DIV   = 0x01;
    constexpr uint32_t DIVU  = 0x01;
    constexpr uint32_t REM   = 0x01;
    constexpr uint32_t REMU  = 0x01;
    
    constexpr uint32_t MULW  = 0x01;
    constexpr uint32_t DIVW  = 0x01;
    constexpr uint32_t DIVUW = 0x01;
    constexpr uint32_t REMW  = 0x01;
    constexpr uint32_t REMUW = 0x01;
    constexpr uint32_t ADDW  = 0x00;
    constexpr uint32_t SUBW  = 0x20;
    constexpr uint32_t SLLW  = 0x00;
    constexpr uint32_t SRLW  = 0x00;
    constexpr uint32_t SRAW  = 0x20;
}

namespace AmoFunct5 {
    constexpr uint32_t AMOSWAP = 0x01;
    constexpr uint32_t AMOADD  = 0x00;
    constexpr uint32_t AMOXOR  = 0x04;
    constexpr uint32_t AMOAND  = 0x0C;
    constexpr uint32_t AMOOR   = 0x08;
    constexpr uint32_t AMOMIN  = 0x10;
    constexpr uint32_t AMOMAX  = 0x14;
    constexpr uint32_t AMOMINU = 0x18;
    constexpr uint32_t AMOMAXU = 0x1C;
    constexpr uint32_t LR      = 0x02;
    constexpr uint32_t SC      = 0x03;
}

class RiscvDecoder {
public:
    RiscvDecoder();
    ~RiscvDecoder();
    
    RiscvInstruction decode(uint32_t instruction);
    RiscvInstruction decode64(uint32_t instruction);
    RiscvInstruction decodeCompressed(uint16_t instruction);
    bool isValid(uint32_t instruction) const;
    bool isCompressed(uint32_t instruction) const;
    
private:
    class Impl;
    Impl* pImpl;
    
    void decodeRType(RiscvInstruction& inst, uint32_t instruction);
    void decodeIType(RiscvInstruction& inst, uint32_t instruction);
    void decodeSType(RiscvInstruction& inst, uint32_t instruction);
    void decodeBType(RiscvInstruction& inst, uint32_t instruction);
    void decodeUType(RiscvInstruction& inst, uint32_t instruction);
    void decodeJType(RiscvInstruction& inst, uint32_t instruction);
    
    void decodeRV64I(RiscvInstruction& inst);
    void decodeRV64M(RiscvInstruction& inst);
    void decodeRV64A(RiscvInstruction& inst);
    void decodeRV64F(RiscvInstruction& inst);
    void decodeRV64D(RiscvInstruction& inst);
    void decodeRV64C(RiscvInstruction& inst, uint16_t instruction);
    
    int32_t signExtend(uint32_t value, int bits) const;
    int64_t signExtend64(uint32_t value, int bits) const;
};

}

#endif

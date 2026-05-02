#include "riscv_decoder.h"
#include <cstring>

namespace riscv_to_x64 {

class RiscvDecoder::Impl {
public:
};

RiscvDecoder::RiscvDecoder() : pImpl(new Impl()) {}

RiscvDecoder::~RiscvDecoder() {
    delete pImpl;
}

int32_t RiscvDecoder::signExtend(uint32_t value, int bits) const {
    uint32_t sign_bit = 1U << (bits - 1);
    if (value & sign_bit) {
        uint32_t mask = ~((1U << bits) - 1);
        return static_cast<int32_t>(value | mask);
    }
    return static_cast<int32_t>(value);
}

int64_t RiscvDecoder::signExtend64(uint32_t value, int bits) const {
    uint32_t sign_bit = 1U << (bits - 1);
    if (value & sign_bit) {
        uint64_t mask = ~((1ULL << bits) - 1);
        return static_cast<int64_t>(value | mask);
    }
    return static_cast<int64_t>(value);
}

void RiscvDecoder::decodeRType(RiscvInstruction& inst, uint32_t instruction) {
    inst.type = InstructionType::R_TYPE;
    inst.opcode = instruction & 0x7F;
    inst.rd = (instruction >> 7) & 0x1F;
    inst.funct3 = (instruction >> 12) & 0x7;
    inst.rs1 = (instruction >> 15) & 0x1F;
    inst.rs2 = (instruction >> 20) & 0x1F;
    inst.funct7 = (instruction >> 25) & 0x7F;
}

void RiscvDecoder::decodeIType(RiscvInstruction& inst, uint32_t instruction) {
    inst.type = InstructionType::I_TYPE;
    inst.opcode = instruction & 0x7F;
    inst.rd = (instruction >> 7) & 0x1F;
    inst.funct3 = (instruction >> 12) & 0x7;
    inst.rs1 = (instruction >> 15) & 0x1F;
    inst.imm = signExtend((instruction >> 20) & 0xFFF, 12);
    inst.imm64 = inst.imm;
}

void RiscvDecoder::decodeSType(RiscvInstruction& inst, uint32_t instruction) {
    inst.type = InstructionType::S_TYPE;
    inst.opcode = instruction & 0x7F;
    inst.funct3 = (instruction >> 12) & 0x7;
    inst.rs1 = (instruction >> 15) & 0x1F;
    inst.rs2 = (instruction >> 20) & 0x1F;
    uint32_t imm_4_0 = (instruction >> 7) & 0x1F;
    uint32_t imm_11_5 = (instruction >> 25) & 0x7F;
    uint32_t imm = (imm_11_5 << 5) | imm_4_0;
    inst.imm = signExtend(imm, 12);
    inst.imm64 = inst.imm;
}

void RiscvDecoder::decodeBType(RiscvInstruction& inst, uint32_t instruction) {
    inst.type = InstructionType::B_TYPE;
    inst.opcode = instruction & 0x7F;
    inst.funct3 = (instruction >> 12) & 0x7;
    inst.rs1 = (instruction >> 15) & 0x1F;
    inst.rs2 = (instruction >> 20) & 0x1F;
    
    uint32_t imm_12 = (instruction >> 31) & 0x1;
    uint32_t imm_10_5 = (instruction >> 25) & 0x3F;
    uint32_t imm_4_1 = (instruction >> 8) & 0xF;
    uint32_t imm_11 = (instruction >> 7) & 0x1;
    
    uint32_t imm = (imm_12 << 12) | (imm_11 << 11) | (imm_10_5 << 5) | (imm_4_1 << 1);
    inst.imm = signExtend(imm, 13);
    inst.imm64 = inst.imm;
}

void RiscvDecoder::decodeUType(RiscvInstruction& inst, uint32_t instruction) {
    inst.type = InstructionType::U_TYPE;
    inst.opcode = instruction & 0x7F;
    inst.rd = (instruction >> 7) & 0x1F;
    inst.imm = static_cast<int32_t>(instruction & 0xFFFFF000);
    inst.imm64 = inst.imm;
}

void RiscvDecoder::decodeJType(RiscvInstruction& inst, uint32_t instruction) {
    inst.type = InstructionType::J_TYPE;
    inst.opcode = instruction & 0x7F;
    inst.rd = (instruction >> 7) & 0x1F;
    
    uint32_t imm_20 = (instruction >> 31) & 0x1;
    uint32_t imm_10_1 = (instruction >> 21) & 0x3FF;
    uint32_t imm_11 = (instruction >> 20) & 0x1;
    uint32_t imm_19_12 = (instruction >> 12) & 0xFF;
    
    uint32_t imm = (imm_20 << 20) | (imm_19_12 << 12) | (imm_11 << 11) | (imm_10_1 << 1);
    inst.imm = signExtend(imm, 21);
    inst.imm64 = inst.imm;
}

void RiscvDecoder::decodeRV64I(RiscvInstruction& inst) {
    inst.extension = ExtensionType::RV64I;
    
    switch (inst.opcode) {
        case Opcodes::LUI:
            inst.mnemonic = "LUI";
            inst.valid = true;
            break;
            
        case Opcodes::AUIPC:
            inst.mnemonic = "AUIPC";
            inst.valid = true;
            break;
            
        case Opcodes::JAL:
            inst.mnemonic = "JAL";
            inst.valid = true;
            break;
            
        case Opcodes::JALR:
            inst.mnemonic = "JALR";
            inst.valid = true;
            break;
            
        case Opcodes::BRANCH:
            switch (inst.funct3) {
                case Funct3::BEQ:  inst.mnemonic = "BEQ";  break;
                case Funct3::BNE:  inst.mnemonic = "BNE";  break;
                case Funct3::BLT:  inst.mnemonic = "BLT";  break;
                case Funct3::BGE:  inst.mnemonic = "BGE";  break;
                case Funct3::BLTU: inst.mnemonic = "BLTU"; break;
                case Funct3::BGEU: inst.mnemonic = "BGEU"; break;
                default: inst.mnemonic = "UNKNOWN_BRANCH"; inst.valid = false; return;
            }
            inst.valid = true;
            break;
            
        case Opcodes::LOAD:
            switch (inst.funct3) {
                case Funct3::LB:  inst.mnemonic = "LB";  break;
                case Funct3::LH:  inst.mnemonic = "LH";  break;
                case Funct3::LW:  inst.mnemonic = "LW";  break;
                case Funct3::LD:  inst.mnemonic = "LD";  inst.is_64bit = true; break;
                case Funct3::LBU: inst.mnemonic = "LBU"; break;
                case Funct3::LHU: inst.mnemonic = "LHU"; break;
                case Funct3::LWU: inst.mnemonic = "LWU"; inst.is_64bit = true; break;
                default: inst.mnemonic = "UNKNOWN_LOAD"; inst.valid = false; return;
            }
            inst.valid = true;
            break;
            
        case Opcodes::STORE:
            switch (inst.funct3) {
                case Funct3::SB: inst.mnemonic = "SB"; break;
                case Funct3::SH: inst.mnemonic = "SH"; break;
                case Funct3::SW: inst.mnemonic = "SW"; break;
                case Funct3::SD: inst.mnemonic = "SD"; inst.is_64bit = true; break;
                default: inst.mnemonic = "UNKNOWN_STORE"; inst.valid = false; return;
            }
            inst.valid = true;
            break;
            
        case Opcodes::IMM:
            switch (inst.funct3) {
                case Funct3::ADD_SUB_MUL:
                    inst.mnemonic = "ADDI";
                    break;
                case Funct3::SLL_MULH:
                    inst.mnemonic = "SLLI";
                    break;
                case Funct3::SLT_MULHSU:
                    inst.mnemonic = "SLTI";
                    break;
                case Funct3::SLTU_MULHU:
                    inst.mnemonic = "SLTIU";
                    break;
                case Funct3::XOR_DIV:
                    inst.mnemonic = "XORI";
                    break;
                case Funct3::SRL_SRA_DIVU:
                    if (inst.funct7 == Funct7::SRA) {
                        inst.mnemonic = "SRAI";
                    } else {
                        inst.mnemonic = "SRLI";
                    }
                    break;
                case Funct3::OR_REM:
                    inst.mnemonic = "ORI";
                    break;
                case Funct3::AND_REMU:
                    inst.mnemonic = "ANDI";
                    break;
                default:
                    inst.mnemonic = "UNKNOWN_IMM";
                    inst.valid = false;
                    return;
            }
            inst.valid = true;
            break;
            
        case Opcodes::IMM_W:
            switch (inst.funct3) {
                case Funct3::ADD_SUB_MUL:
                    inst.mnemonic = "ADDIW";
                    inst.is_64bit = true;
                    break;
                case Funct3::SLL_MULH:
                    inst.mnemonic = "SLLIW";
                    inst.is_64bit = true;
                    break;
                case Funct3::SRL_SRA_DIVU:
                    if (inst.funct7 == Funct7::SRAW) {
                        inst.mnemonic = "SRAIW";
                    } else {
                        inst.mnemonic = "SRLIW";
                    }
                    inst.is_64bit = true;
                    break;
                default:
                    inst.mnemonic = "UNKNOWN_IMM_W";
                    inst.valid = false;
                    return;
            }
            inst.valid = true;
            break;
            
        case Opcodes::REG:
            switch (inst.funct3) {
                case Funct3::ADD_SUB_MUL:
                    if (inst.funct7 == Funct7::SUB) {
                        inst.mnemonic = "SUB";
                    } else {
                        inst.mnemonic = "ADD";
                    }
                    break;
                case Funct3::SLL_MULH:
                    inst.mnemonic = "SLL";
                    break;
                case Funct3::SLT_MULHSU:
                    inst.mnemonic = "SLT";
                    break;
                case Funct3::SLTU_MULHU:
                    inst.mnemonic = "SLTU";
                    break;
                case Funct3::XOR_DIV:
                    inst.mnemonic = "XOR";
                    break;
                case Funct3::SRL_SRA_DIVU:
                    if (inst.funct7 == Funct7::SRA) {
                        inst.mnemonic = "SRA";
                    } else {
                        inst.mnemonic = "SRL";
                    }
                    break;
                case Funct3::OR_REM:
                    inst.mnemonic = "OR";
                    break;
                case Funct3::AND_REMU:
                    inst.mnemonic = "AND";
                    break;
                default:
                    inst.mnemonic = "UNKNOWN_REG";
                    inst.valid = false;
                    return;
            }
            inst.valid = true;
            break;
            
        case Opcodes::REG_W:
            switch (inst.funct3) {
                case Funct3::ADD_SUB_MUL:
                    if (inst.funct7 == Funct7::SUBW) {
                        inst.mnemonic = "SUBW";
                    } else {
                        inst.mnemonic = "ADDW";
                    }
                    inst.is_64bit = true;
                    break;
                case Funct3::SLL_MULH:
                    inst.mnemonic = "SLLW";
                    inst.is_64bit = true;
                    break;
                case Funct3::SRL_SRA_DIVU:
                    if (inst.funct7 == Funct7::SRAW) {
                        inst.mnemonic = "SRAW";
                    } else {
                        inst.mnemonic = "SRLW";
                    }
                    inst.is_64bit = true;
                    break;
                default:
                    inst.mnemonic = "UNKNOWN_REG_W";
                    inst.valid = false;
                    return;
            }
            inst.valid = true;
            break;
            
        case Opcodes::SYSTEM:
            {
                uint32_t funct12 = (inst.raw >> 20) & 0xFFF;
                if (funct12 == 0x000) {
                    inst.mnemonic = "ECALL";
                } else if (funct12 == 0x001) {
                    inst.mnemonic = "EBREAK";
                } else {
                    inst.mnemonic = "SYSTEM";
                }
                inst.valid = true;
            }
            break;
            
        case Opcodes::FENCE:
            inst.mnemonic = "FENCE";
            inst.valid = true;
            break;
            
        default:
            inst.mnemonic = "UNKNOWN";
            inst.valid = false;
            break;
    }
}

void RiscvDecoder::decodeRV64M(RiscvInstruction& inst) {
    inst.extension = ExtensionType::RV64M;
    
    if (inst.opcode == Opcodes::REG && inst.funct7 == 0x01) {
        switch (inst.funct3) {
            case Funct3::ADD_SUB_MUL:
                inst.mnemonic = "MUL";
                inst.valid = true;
                break;
            case Funct3::SLL_MULH:
                inst.mnemonic = "MULH";
                inst.valid = true;
                break;
            case Funct3::SLT_MULHSU:
                inst.mnemonic = "MULHSU";
                inst.valid = true;
                break;
            case Funct3::SLTU_MULHU:
                inst.mnemonic = "MULHU";
                inst.valid = true;
                break;
            case Funct3::XOR_DIV:
                inst.mnemonic = "DIV";
                inst.valid = true;
                break;
            case Funct3::SRL_SRA_DIVU:
                inst.mnemonic = "DIVU";
                inst.valid = true;
                break;
            case Funct3::OR_REM:
                inst.mnemonic = "REM";
                inst.valid = true;
                break;
            case Funct3::AND_REMU:
                inst.mnemonic = "REMU";
                inst.valid = true;
                break;
            default:
                inst.mnemonic = "UNKNOWN_M";
                inst.valid = false;
                break;
        }
    } else if (inst.opcode == Opcodes::REG_W && inst.funct7 == 0x01) {
        inst.is_64bit = true;
        switch (inst.funct3) {
            case Funct3::ADD_SUB_MUL:
                inst.mnemonic = "MULW";
                inst.valid = true;
                break;
            case Funct3::XOR_DIV:
                inst.mnemonic = "DIVW";
                inst.valid = true;
                break;
            case Funct3::SRL_SRA_DIVU:
                inst.mnemonic = "DIVUW";
                inst.valid = true;
                break;
            case Funct3::OR_REM:
                inst.mnemonic = "REMW";
                inst.valid = true;
                break;
            case Funct3::AND_REMU:
                inst.mnemonic = "REMUW";
                inst.valid = true;
                break;
            default:
                inst.mnemonic = "UNKNOWN_MW";
                inst.valid = false;
                break;
        }
    } else {
        inst.mnemonic = "UNKNOWN_M_EXT";
        inst.valid = false;
    }
}

void RiscvDecoder::decodeRV64A(RiscvInstruction& inst) {
    inst.extension = ExtensionType::RV64A;
    inst.funct5 = (inst.funct7 >> 2) & 0x1F;
    inst.aq = (inst.funct7 >> 1) & 0x1;
    inst.rl = inst.funct7 & 0x1;
    
    if (inst.opcode == Opcodes::AMO) {
        switch (inst.funct5) {
            case AmoFunct5::LR:
                if (inst.funct3 == Funct3::LR_W) {
                    inst.mnemonic = "LR.W";
                    inst.valid = true;
                } else if (inst.funct3 == Funct3::LR_D) {
                    inst.mnemonic = "LR.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_LR";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::SC:
                if (inst.funct3 == Funct3::SC_W) {
                    inst.mnemonic = "SC.W";
                    inst.valid = true;
                } else if (inst.funct3 == Funct3::SC_D) {
                    inst.mnemonic = "SC.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_SC";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOSWAP:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOSWAP.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOSWAP.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOSWAP";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOADD:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOADD.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOADD.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOADD";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOXOR:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOXOR.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOXOR.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOXOR";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOAND:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOAND.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOAND.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOAND";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOOR:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOOR.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOOR.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOOR";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOMIN:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOMIN.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOMIN.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOMIN";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOMAX:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOMAX.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOMAX.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOMAX";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOMINU:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOMINU.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOMINU.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOMINU";
                    inst.valid = false;
                }
                break;
                
            case AmoFunct5::AMOMAXU:
                if (inst.funct3 == 0x2) {
                    inst.mnemonic = "AMOMAXU.W";
                    inst.valid = true;
                } else if (inst.funct3 == 0x3) {
                    inst.mnemonic = "AMOMAXU.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                } else {
                    inst.mnemonic = "UNKNOWN_AMOMAXU";
                    inst.valid = false;
                }
                break;
                
            default:
                inst.mnemonic = "UNKNOWN_AMO";
                inst.valid = false;
                break;
        }
    } else {
        inst.mnemonic = "UNKNOWN_A_EXT";
        inst.valid = false;
    }
}

void RiscvDecoder::decodeRV64F(RiscvInstruction& inst) {
    inst.extension = ExtensionType::RV64F;
    
    switch (inst.opcode) {
        case Opcodes::LOAD_FP:
            if (inst.funct3 == 0x2) {
                inst.mnemonic = "FLW";
                inst.valid = true;
            } else {
                inst.mnemonic = "UNKNOWN_FLW";
                inst.valid = false;
            }
            break;
            
        case Opcodes::STORE_FP:
            if (inst.funct3 == 0x2) {
                inst.mnemonic = "FSW";
                inst.valid = true;
            } else {
                inst.mnemonic = "UNKNOWN_FSW";
                inst.valid = false;
            }
            break;
            
        case Opcodes::FP:
            inst.funct7 = (inst.raw >> 25) & 0x7F;
            inst.rs2 = (inst.raw >> 20) & 0x1F;
            
            switch (inst.funct7) {
                case 0x00:
                    inst.mnemonic = "FADD.S";
                    inst.valid = true;
                    break;
                case 0x04:
                    inst.mnemonic = "FSUB.S";
                    inst.valid = true;
                    break;
                case 0x08:
                    inst.mnemonic = "FMUL.S";
                    inst.valid = true;
                    break;
                case 0x0C:
                    inst.mnemonic = "FDIV.S";
                    inst.valid = true;
                    break;
                case 0x2C:
                    inst.mnemonic = "FSQRT.S";
                    inst.valid = true;
                    break;
                case 0x10:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FSGNJ.S"; break;
                        case 0x1: inst.mnemonic = "FSGNJN.S"; break;
                        case 0x2: inst.mnemonic = "FSGNJX.S"; break;
                        default: inst.mnemonic = "UNKNOWN_FSGNJ"; inst.valid = false; return;
                    }
                    inst.valid = true;
                    break;
                case 0x14:
                    if (inst.funct3 == 0x0) {
                        inst.mnemonic = "FMIN.S";
                    } else {
                        inst.mnemonic = "FMAX.S";
                    }
                    inst.valid = true;
                    break;
                case 0x50:
                    inst.mnemonic = "FCVT.W.S";
                    inst.valid = true;
                    break;
                case 0x58:
                    inst.mnemonic = "FCVT.WU.S";
                    inst.valid = true;
                    break;
                case 0x60:
                    if (inst.rs2 == 0x0) {
                        inst.mnemonic = "FCVT.S.W";
                    } else if (inst.rs2 == 0x1) {
                        inst.mnemonic = "FCVT.S.WU";
                    } else {
                        inst.mnemonic = "UNKNOWN_FCVT_S_W";
                        inst.valid = false;
                        return;
                    }
                    inst.valid = true;
                    break;
                case 0x70:
                    if (inst.funct3 == 0x0 && inst.rs2 == 0x0) {
                        inst.mnemonic = "FMV.X.W";
                        inst.valid = true;
                    } else if (inst.funct3 == 0x1) {
                        inst.mnemonic = "FCLASS.S";
                        inst.valid = true;
                    } else {
                        inst.mnemonic = "UNKNOWN_FMV_X_W";
                        inst.valid = false;
                    }
                    break;
                case 0x78:
                    if (inst.funct3 == 0x0 && inst.rs2 == 0x0) {
                        inst.mnemonic = "FMV.W.X";
                        inst.valid = true;
                    } else {
                        inst.mnemonic = "UNKNOWN_FMV_W_X";
                        inst.valid = false;
                    }
                    break;
                case 0x20:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FCVT.L.S"; break;
                        case 0x1: inst.mnemonic = "FCVT.LU.S"; break;
                        default: inst.mnemonic = "UNKNOWN_FCVT_L_S"; inst.valid = false; return;
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x21:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FCVT.S.L"; break;
                        case 0x1: inst.mnemonic = "FCVT.S.LU"; break;
                        default: inst.mnemonic = "UNKNOWN_FCVT_S_L"; inst.valid = false; return;
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x44:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FEQ.S"; break;
                        case 0x1: inst.mnemonic = "FLT.S"; break;
                        case 0x2: inst.mnemonic = "FLE.S"; break;
                        default: inst.mnemonic = "UNKNOWN_FCMP"; inst.valid = false; return;
                    }
                    inst.valid = true;
                    break;
                default:
                    inst.mnemonic = "UNKNOWN_FP_S";
                    inst.valid = false;
                    break;
            }
            break;
            
        case Opcodes::MADD:
            inst.mnemonic = "FMADD.S";
            inst.valid = true;
            break;
            
        case Opcodes::MSUB:
            inst.mnemonic = "FMSUB.S";
            inst.valid = true;
            break;
            
        case Opcodes::NMSUB:
            inst.mnemonic = "FNMSUB.S";
            inst.valid = true;
            break;
            
        case Opcodes::NMADD:
            inst.mnemonic = "FNMADD.S";
            inst.valid = true;
            break;
            
        default:
            inst.mnemonic = "UNKNOWN_F_EXT";
            inst.valid = false;
            break;
    }
}

void RiscvDecoder::decodeRV64D(RiscvInstruction& inst) {
    inst.extension = ExtensionType::RV64D;
    
    switch (inst.opcode) {
        case Opcodes::LOAD_FP:
            if (inst.funct3 == 0x3) {
                inst.mnemonic = "FLD";
                inst.is_64bit = true;
                inst.valid = true;
            } else {
                inst.mnemonic = "UNKNOWN_FLD";
                inst.valid = false;
            }
            break;
            
        case Opcodes::STORE_FP:
            if (inst.funct3 == 0x3) {
                inst.mnemonic = "FSD";
                inst.is_64bit = true;
                inst.valid = true;
            } else {
                inst.mnemonic = "UNKNOWN_FSD";
                inst.valid = false;
            }
            break;
            
        case Opcodes::FP:
            inst.funct7 = (inst.raw >> 25) & 0x7F;
            inst.rs2 = (inst.raw >> 20) & 0x1F;
            
            switch (inst.funct7) {
                case 0x01:
                    inst.mnemonic = "FADD.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x05:
                    inst.mnemonic = "FSUB.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x09:
                    inst.mnemonic = "FMUL.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x0D:
                    inst.mnemonic = "FDIV.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x2D:
                    inst.mnemonic = "FSQRT.D";
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x11:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FSGNJ.D"; break;
                        case 0x1: inst.mnemonic = "FSGNJN.D"; break;
                        case 0x2: inst.mnemonic = "FSGNJX.D"; break;
                        default: inst.mnemonic = "UNKNOWN_FSGNJ_D"; inst.valid = false; return;
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x15:
                    if (inst.funct3 == 0x0) {
                        inst.mnemonic = "FMIN.D";
                    } else {
                        inst.mnemonic = "FMAX.D";
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x51:
                    inst.mnemonic = "FCVT.W.D";
                    inst.valid = true;
                    break;
                case 0x59:
                    inst.mnemonic = "FCVT.WU.D";
                    inst.valid = true;
                    break;
                case 0x61:
                    if (inst.rs2 == 0x0) {
                        inst.mnemonic = "FCVT.D.W";
                    } else if (inst.rs2 == 0x1) {
                        inst.mnemonic = "FCVT.D.WU";
                    } else {
                        inst.mnemonic = "UNKNOWN_FCVT_D_W";
                        inst.valid = false;
                        return;
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x71:
                    if (inst.funct3 == 0x0 && inst.rs2 == 0x0) {
                        inst.mnemonic = "FMV.X.D";
                        inst.is_64bit = true;
                        inst.valid = true;
                    } else if (inst.funct3 == 0x1) {
                        inst.mnemonic = "FCLASS.D";
                        inst.is_64bit = true;
                        inst.valid = true;
                    } else {
                        inst.mnemonic = "UNKNOWN_FMV_X_D";
                        inst.valid = false;
                    }
                    break;
                case 0x79:
                    if (inst.funct3 == 0x0 && inst.rs2 == 0x0) {
                        inst.mnemonic = "FMV.D.X";
                        inst.is_64bit = true;
                        inst.valid = true;
                    } else {
                        inst.mnemonic = "UNKNOWN_FMV_D_X";
                        inst.valid = false;
                    }
                    break;
                case 0x22:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FCVT.L.D"; break;
                        case 0x1: inst.mnemonic = "FCVT.LU.D"; break;
                        default: inst.mnemonic = "UNKNOWN_FCVT_L_D"; inst.valid = false; return;
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x23:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FCVT.D.L"; break;
                        case 0x1: inst.mnemonic = "FCVT.D.LU"; break;
                        default: inst.mnemonic = "UNKNOWN_FCVT_D_L"; inst.valid = false; return;
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x45:
                    switch (inst.funct3) {
                        case 0x0: inst.mnemonic = "FEQ.D"; break;
                        case 0x1: inst.mnemonic = "FLT.D"; break;
                        case 0x2: inst.mnemonic = "FLE.D"; break;
                        default: inst.mnemonic = "UNKNOWN_FCMP_D"; inst.valid = false; return;
                    }
                    inst.is_64bit = true;
                    inst.valid = true;
                    break;
                case 0x20:
                    if (inst.rs2 == 0x1) {
                        inst.mnemonic = "FCVT.S.D";
                        inst.is_64bit = true;
                        inst.valid = true;
                    } else {
                        inst.mnemonic = "UNKNOWN_FCVT_S_D";
                        inst.valid = false;
                    }
                    break;
                case 0x21:
                    if (inst.rs2 == 0x0) {
                        inst.mnemonic = "FCVT.D.S";
                        inst.is_64bit = true;
                        inst.valid = true;
                    } else {
                        inst.mnemonic = "UNKNOWN_FCVT_D_S";
                        inst.valid = false;
                    }
                    break;
                default:
                    inst.mnemonic = "UNKNOWN_FP_D";
                    inst.valid = false;
                    break;
            }
            break;
            
        case Opcodes::MADD:
            inst.mnemonic = "FMADD.D";
            inst.is_64bit = true;
            inst.valid = true;
            break;
            
        case Opcodes::MSUB:
            inst.mnemonic = "FMSUB.D";
            inst.is_64bit = true;
            inst.valid = true;
            break;
            
        case Opcodes::NMSUB:
            inst.mnemonic = "FNMSUB.D";
            inst.is_64bit = true;
            inst.valid = true;
            break;
            
        case Opcodes::NMADD:
            inst.mnemonic = "FNMADD.D";
            inst.is_64bit = true;
            inst.valid = true;
            break;
            
        default:
            inst.mnemonic = "UNKNOWN_D_EXT";
            inst.valid = false;
            break;
    }
}

RiscvInstruction RiscvDecoder::decode(uint32_t instruction) {
    RiscvInstruction inst;
    inst.raw = instruction;
    inst.valid = false;
    inst.is_64bit = false;
    inst.imm = 0;
    inst.imm64 = 0;
    inst.csr = 0;
    inst.aq = 0;
    inst.rl = 0;
    inst.extension = ExtensionType::UNKNOWN;
    inst.type = InstructionType::UNKNOWN;
    
    inst.opcode = instruction & 0x7F;
    inst.rd = (instruction >> 7) & 0x1F;
    inst.funct3 = (instruction >> 12) & 0x7;
    inst.rs1 = (instruction >> 15) & 0x1F;
    inst.rs2 = (instruction >> 20) & 0x1F;
    inst.funct7 = (instruction >> 25) & 0x7F;
    inst.funct5 = (inst.funct7 >> 2) & 0x1F;
    
    switch (inst.opcode) {
        case Opcodes::LUI:
        case Opcodes::AUIPC:
            decodeUType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::JAL:
            decodeJType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::JALR:
            decodeIType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::BRANCH:
            decodeBType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::LOAD:
            decodeIType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::STORE:
            decodeSType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::IMM:
            decodeIType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::IMM_W:
            decodeIType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        case Opcodes::REG:
            decodeRType(inst, instruction);
            if (inst.funct7 == 0x01) {
                decodeRV64M(inst);
            } else {
                decodeRV64I(inst);
            }
            break;
            
        case Opcodes::REG_W:
            decodeRType(inst, instruction);
            if (inst.funct7 == 0x01) {
                decodeRV64M(inst);
            } else {
                decodeRV64I(inst);
            }
            break;
            
        case Opcodes::AMO:
            decodeRType(inst, instruction);
            decodeRV64A(inst);
            break;
            
        case Opcodes::LOAD_FP:
            decodeIType(inst, instruction);
            if (inst.funct3 == 0x2) {
                decodeRV64F(inst);
            } else if (inst.funct3 == 0x3) {
                decodeRV64D(inst);
            } else {
                inst.mnemonic = "UNKNOWN_LOAD_FP";
                inst.valid = false;
            }
            break;
            
        case Opcodes::STORE_FP:
            decodeSType(inst, instruction);
            if (inst.funct3 == 0x2) {
                decodeRV64F(inst);
            } else if (inst.funct3 == 0x3) {
                decodeRV64D(inst);
            } else {
                inst.mnemonic = "UNKNOWN_STORE_FP";
                inst.valid = false;
            }
            break;
            
        case Opcodes::FP:
            decodeRType(inst, instruction);
            {
                uint32_t funct7 = (instruction >> 25) & 0x7F;
                if (funct7 >= 0x01 && funct7 <= 0x0D) {
                    if (funct7 == 0x01 || funct7 == 0x05 || funct7 == 0x09 || funct7 == 0x0D) {
                        decodeRV64D(inst);
                    } else {
                        decodeRV64F(inst);
                    }
                } else {
                    decodeRV64F(inst);
                }
            }
            break;
            
        case Opcodes::MADD:
        case Opcodes::MSUB:
        case Opcodes::NMSUB:
        case Opcodes::NMADD:
            decodeRType(inst, instruction);
            {
                uint32_t funct2 = (instruction >> 25) & 0x3;
                if (funct2 == 0x0) {
                    decodeRV64F(inst);
                } else if (funct2 == 0x1) {
                    decodeRV64D(inst);
                } else {
                    inst.mnemonic = "UNKNOWN_FMADD";
                    inst.valid = false;
                }
            }
            break;
            
        case Opcodes::SYSTEM:
            decodeIType(inst, instruction);
            inst.csr = (instruction >> 20) & 0xFFF;
            decodeRV64I(inst);
            break;
            
        case Opcodes::FENCE:
            decodeIType(inst, instruction);
            decodeRV64I(inst);
            break;
            
        default:
            inst.mnemonic = "UNKNOWN_OPCODE";
            inst.valid = false;
            break;
    }
    
    return inst;
}

RiscvInstruction RiscvDecoder::decode64(uint32_t instruction) {
    RiscvInstruction inst = decode(instruction);
    inst.is_64bit = true;
    return inst;
}

bool RiscvDecoder::isValid(uint32_t instruction) const {
    uint32_t opcode = instruction & 0x7F;
    return opcode != 0x00;
}

bool RiscvDecoder::isCompressed(uint32_t instruction) const {
    return (instruction & 0x3) != 0x3;
}

void RiscvDecoder::decodeRV64C(RiscvInstruction& inst, uint16_t instruction) {
    inst.extension = ExtensionType::RV64C;
    inst.is_compressed = true;
    inst.valid = true;
    
    uint32_t opcode = instruction & 0x3;
    uint32_t funct3 = (instruction >> 13) & 0x7;
    
    auto getCReg = [](uint32_t reg) { return reg + 8; };
    
    auto getImmCI = [](uint16_t inst) -> int32_t {
        int32_t imm = 0;
        imm |= ((inst >> 2) & 0x1F);
        imm |= (((inst >> 12) & 0x1) << 5);
        if (imm & 0x20) imm |= 0xFFFFFFC0;
        return imm;
    };
    
    auto getImmCJ = [](uint16_t inst) -> int32_t {
        int32_t imm = 0;
        imm |= (((inst >> 2) & 0x1) << 5);
        imm |= (((inst >> 3) & 0x1) << 1);
        imm |= (((inst >> 4) & 0x1) << 0);
        imm |= (((inst >> 5) & 0x1) << 7);
        imm |= (((inst >> 6) & 0x1) << 6);
        imm |= (((inst >> 7) & 0x1) << 10);
        imm |= (((inst >> 8) & 0x1) << 8);
        imm |= (((inst >> 9) & 0x1) << 9);
        imm |= (((inst >> 10) & 0x1) << 4);
        imm |= (((inst >> 11) & 0x1) << 11);
        if (imm & 0x800) imm |= 0xFFFFF000;
        return imm;
    };
    
    switch (opcode) {
        case 0x0:
            switch (funct3) {
                case 0x0:
                    if (instruction == 0x0000) {
                        inst.mnemonic = "C_ILLEGAL";
                        inst.valid = false;
                    } else {
                        inst.mnemonic = "C_ADDI4SPN";
                        inst.rd = getCReg((instruction >> 7) & 0x7);
                        inst.rs1 = 2;
                        uint32_t nzuimm_5_4 = (instruction >> 11) & 0x3;
                        uint32_t nzuimm_9_6 = (instruction >> 7) & 0xF;
                        uint32_t nzuimm_2 = (instruction >> 6) & 0x1;
                        uint32_t nzuimm_3 = (instruction >> 5) & 0x1;
                        inst.imm = (nzuimm_9_6 << 6) | (nzuimm_5_4 << 4) | (nzuimm_3 << 3) | (nzuimm_2 << 2);
                    }
                    break;
                case 0x2:
                    inst.mnemonic = "C_LW";
                    inst.rd = getCReg((instruction >> 2) & 0x7);
                    inst.rs1 = getCReg((instruction >> 7) & 0x7);
                    inst.imm = ((instruction >> 10) & 0x7) << 3 |
                               ((instruction >> 5) & 0x3) << 6 |
                               ((instruction >> 6) & 0x1) << 2;
                    break;
                case 0x3:
                    inst.mnemonic = "C_LD";
                    inst.rd = getCReg((instruction >> 2) & 0x7);
                    inst.rs1 = getCReg((instruction >> 7) & 0x7);
                    inst.imm = ((instruction >> 10) & 0x7) << 3 |
                               ((instruction >> 5) & 0x7) << 6;
                    break;
                case 0x6:
                    inst.mnemonic = "C_SW";
                    inst.rs2 = getCReg((instruction >> 2) & 0x7);
                    inst.rs1 = getCReg((instruction >> 7) & 0x7);
                    inst.imm = ((instruction >> 10) & 0x7) << 3 |
                               ((instruction >> 5) & 0x3) << 6 |
                               ((instruction >> 6) & 0x1) << 2;
                    break;
                case 0x7:
                    inst.mnemonic = "C_SD";
                    inst.rs2 = getCReg((instruction >> 2) & 0x7);
                    inst.rs1 = getCReg((instruction >> 7) & 0x7);
                    inst.imm = ((instruction >> 10) & 0x7) << 3 |
                               ((instruction >> 5) & 0x7) << 6;
                    break;
                default:
                    inst.mnemonic = "C_UNKNOWN_0";
                    inst.valid = false;
            }
            break;
            
        case 0x1:
            switch (funct3) {
                case 0x0:
                    inst.mnemonic = "C_NOP";
                    inst.imm = getImmCI(instruction);
                    if (inst.imm != 0) {
                        inst.mnemonic = "C_ADDI";
                        inst.rd = (instruction >> 7) & 0x1F;
                        inst.rs1 = inst.rd;
                    }
                    break;
                case 0x1:
                    inst.mnemonic = "C_ADDIW";
                    inst.rd = (instruction >> 7) & 0x1F;
                    inst.rs1 = inst.rd;
                    inst.imm = getImmCI(instruction);
                    inst.is_64bit = true;
                    break;
                case 0x2:
                    inst.mnemonic = "C_LI";
                    inst.rd = (instruction >> 7) & 0x1F;
                    inst.rs1 = 0;
                    inst.imm = getImmCI(instruction);
                    break;
                case 0x3:
                    inst.rd = (instruction >> 7) & 0x1F;
                    if (inst.rd == 2) {
                        inst.mnemonic = "C_ADDI16SP";
                        inst.rs1 = 2;
                        inst.imm = (((instruction >> 12) & 0x1) << 9) |
                                   (((instruction >> 5) & 0x1) << 4) |
                                   (((instruction >> 2) & 0x1) << 5) |
                                   (((instruction >> 6) & 0x1) << 6) |
                                   (((instruction >> 3) & 0x3) << 7);
                        if (inst.imm & 0x200) inst.imm |= 0xFFFFFC00;
                    } else {
                        inst.mnemonic = "C_LUI";
                        inst.imm = getImmCI(instruction) << 12;
                    }
                    break;
                case 0x4:
                    {
                        uint32_t funct2 = (instruction >> 10) & 0x3;
                        inst.rs1 = getCReg((instruction >> 7) & 0x7);
                        switch (funct2) {
                            case 0x0:
                                inst.mnemonic = "C_SRLI";
                                inst.rd = inst.rs1;
                                inst.imm = ((instruction >> 2) & 0x1F);
                                break;
                            case 0x1:
                                inst.mnemonic = "C_SRAI";
                                inst.rd = inst.rs1;
                                inst.imm = ((instruction >> 2) & 0x1F);
                                break;
                            case 0x2:
                                inst.mnemonic = "C_ANDI";
                                inst.rd = inst.rs1;
                                inst.imm = (((instruction >> 12) & 0x1) << 5) |
                                           ((instruction >> 2) & 0x1F);
                                if (inst.imm & 0x20) inst.imm |= 0xFFFFFFC0;
                                break;
                            case 0x3:
                                {
                                    uint32_t funct2_2 = (instruction >> 5) & 0x3;
                                    inst.rs2 = getCReg((instruction >> 2) & 0x7);
                                    inst.rd = inst.rs1;
                                    switch (funct2_2) {
                                        case 0x0: inst.mnemonic = "C_SUB"; break;
                                        case 0x1: inst.mnemonic = "C_XOR"; break;
                                        case 0x2: inst.mnemonic = "C_OR"; break;
                                        case 0x3: inst.mnemonic = "C_AND"; break;
                                    }
                                }
                                break;
                        }
                    }
                    break;
                case 0x5:
                    inst.mnemonic = "C_J";
                    inst.imm = getImmCJ(instruction);
                    break;
                case 0x6:
                    inst.mnemonic = "C_BEQZ";
                    inst.rs1 = getCReg((instruction >> 7) & 0x7);
                    inst.imm = (((instruction >> 12) & 0x1) << 8) |
                               (((instruction >> 5) & 0x3) << 6) |
                               (((instruction >> 10) & 0x3) << 3) |
                               (((instruction >> 3) & 0x3) << 1) |
                               (((instruction >> 2) & 0x1) << 5);
                    if (inst.imm & 0x100) inst.imm |= 0xFFFFFF00;
                    break;
                case 0x7:
                    inst.mnemonic = "C_BNEZ";
                    inst.rs1 = getCReg((instruction >> 7) & 0x7);
                    inst.imm = (((instruction >> 12) & 0x1) << 8) |
                               (((instruction >> 5) & 0x3) << 6) |
                               (((instruction >> 10) & 0x3) << 3) |
                               (((instruction >> 3) & 0x3) << 1) |
                               (((instruction >> 2) & 0x1) << 5);
                    if (inst.imm & 0x100) inst.imm |= 0xFFFFFF00;
                    break;
            }
            break;
            
        case 0x2:
            switch (funct3) {
                case 0x0:
                    inst.mnemonic = "C_SLLI";
                    inst.rd = (instruction >> 7) & 0x1F;
                    inst.rs1 = inst.rd;
                    inst.imm = (((instruction >> 12) & 0x1) << 5) |
                               ((instruction >> 2) & 0x1F);
                    break;
                case 0x2:
                    inst.mnemonic = "C_LWSP";
                    inst.rd = (instruction >> 7) & 0x1F;
                    inst.rs1 = 2;
                    inst.imm = (((instruction >> 12) & 0x1) << 5) |
                               (((instruction >> 4) & 0x7) << 2) |
                               (((instruction >> 2) & 0x3) << 6);
                    break;
                case 0x3:
                    inst.mnemonic = "C_LDSP";
                    inst.rd = (instruction >> 7) & 0x1F;
                    inst.rs1 = 2;
                    inst.imm = (((instruction >> 12) & 0x1) << 5) |
                               (((instruction >> 5) & 0x7) << 3) |
                               (((instruction >> 2) & 0x7) << 6);
                    break;
                case 0x4:
                    if (((instruction >> 12) & 0x1) == 0) {
                        inst.rs1 = (instruction >> 7) & 0x1F;
                        inst.rs2 = (instruction >> 2) & 0x1F;
                        if (inst.rs2 == 0) {
                            inst.mnemonic = "C_JR";
                        } else {
                            inst.mnemonic = "C_MV";
                            inst.rd = inst.rs1;
                        }
                    } else {
                        inst.rs1 = (instruction >> 7) & 0x1F;
                        inst.rs2 = (instruction >> 2) & 0x1F;
                        if (inst.rs1 == 0 && inst.rs2 == 0) {
                            inst.mnemonic = "C_EBREAK";
                        } else if (inst.rs2 == 0) {
                            inst.mnemonic = "C_JALR";
                            inst.rd = 1;
                        } else {
                            inst.mnemonic = "C_ADD";
                            inst.rd = inst.rs1;
                        }
                    }
                    break;
                case 0x6:
                    inst.mnemonic = "C_SWSP";
                    inst.rs1 = 2;
                    inst.rs2 = (instruction >> 2) & 0x1F;
                    inst.imm = (((instruction >> 9) & 0xF) << 2) |
                               (((instruction >> 7) & 0x3) << 6);
                    break;
                case 0x7:
                    inst.mnemonic = "C_SDSP";
                    inst.rs1 = 2;
                    inst.rs2 = (instruction >> 2) & 0x1F;
                    inst.imm = (((instruction >> 10) & 0x7) << 3) |
                               (((instruction >> 7) & 0x7) << 6);
                    break;
                default:
                    inst.mnemonic = "C_UNKNOWN_2";
                    inst.valid = false;
            }
            break;
            
        default:
            inst.mnemonic = "C_UNKNOWN";
            inst.valid = false;
    }
}

RiscvInstruction RiscvDecoder::decodeCompressed(uint16_t instruction) {
    RiscvInstruction inst;
    inst.raw = instruction;
    inst.valid = false;
    inst.is_64bit = false;
    inst.is_compressed = true;
    inst.imm = 0;
    inst.imm64 = 0;
    inst.csr = 0;
    inst.aq = 0;
    inst.rl = 0;
    inst.extension = ExtensionType::RV64C;
    inst.type = InstructionType::UNKNOWN;
    
    decodeRV64C(inst, instruction);
    
    return inst;
}

}

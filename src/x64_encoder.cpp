#include "x64_encoder.h"
#include <cstring>
#include <algorithm>

namespace riscv_to_x64 {

class X64Encoder::Impl {
public:
    std::array<uint32_t, 32> reg_mapping;
    uint32_t sp_reg;
    
    Impl() {
        initDefaultRegisterMapping();
        sp_reg = X64Reg::RSP;
    }
    
    void initDefaultRegisterMapping() {
        reg_mapping[0] = X64Reg::RAX;
        reg_mapping[1] = X64Reg::RBX;
        reg_mapping[2] = X64Reg::RSP;
        reg_mapping[3] = X64Reg::RDX;
        reg_mapping[4] = X64Reg::RCX;
        reg_mapping[5] = X64Reg::R8;
        reg_mapping[6] = X64Reg::R9;
        reg_mapping[7] = X64Reg::R10;
        reg_mapping[8] = X64Reg::R11;
        reg_mapping[9] = X64Reg::R12;
        reg_mapping[10] = X64Reg::RDI;
        reg_mapping[11] = X64Reg::RSI;
        reg_mapping[12] = X64Reg::R13;
        reg_mapping[13] = X64Reg::R14;
        reg_mapping[14] = X64Reg::R15;
        reg_mapping[15] = X64Reg::RBP;
        for (int i = 16; i < 32; i++) {
            reg_mapping[i] = i - 16;
        }
    }
    
    uint32_t mapReg(uint32_t riscv_reg) const {
        if (riscv_reg >= 32) return X64Reg::RAX;
        return reg_mapping[riscv_reg];
    }
    
    uint8_t buildRexPrefix(bool w, bool r, bool x, bool b) const {
        uint8_t rex = 0x40;
        if (w) rex |= 0x08;
        if (r) rex |= 0x04;
        if (x) rex |= 0x02;
        if (b) rex |= 0x01;
        return rex;
    }
    
    uint8_t buildModRM(uint8_t mod, uint8_t reg, uint8_t rm) const {
        return ((mod & 0x3) << 6) | ((reg & 0x7) << 3) | (rm & 0x7);
    }
    
    uint8_t buildSIB(uint8_t scale, uint8_t index, uint8_t base) const {
        return ((scale & 0x3) << 6) | ((index & 0x7) << 3) | (base & 0x7);
    }
    
    bool needsRexForReg(uint32_t reg) const {
        return reg >= 8;
    }
    
    void emitByte(std::vector<uint8_t>& code, uint8_t b) {
        code.push_back(b);
    }
    
    void emitWord(std::vector<uint8_t>& code, uint16_t w) {
        code.push_back(w & 0xFF);
        code.push_back((w >> 8) & 0xFF);
    }
    
    void emitDWord(std::vector<uint8_t>& code, uint32_t dw) {
        code.push_back(dw & 0xFF);
        code.push_back((dw >> 8) & 0xFF);
        code.push_back((dw >> 16) & 0xFF);
        code.push_back((dw >> 24) & 0xFF);
    }
    
    void emitQWord(std::vector<uint8_t>& code, uint64_t qw) {
        emitDWord(code, qw & 0xFFFFFFFF);
        emitDWord(code, (qw >> 32) & 0xFFFFFFFF);
    }
    
    void emitImm(std::vector<uint8_t>& code, int64_t imm, int size) {
        if (size == 1) {
            emitByte(code, static_cast<int8_t>(imm));
        } else if (size == 2) {
            emitWord(code, static_cast<int16_t>(imm));
        } else if (size == 4) {
            emitDWord(code, static_cast<int32_t>(imm));
        } else if (size == 8) {
            emitQWord(code, imm);
        }
    }
    
    void emitMovRegReg(std::vector<uint8_t>& code, uint32_t dest, uint32_t src, bool is_64bit) {
        bool dest_ext = needsRexForReg(dest);
        bool src_ext = needsRexForReg(src);
        
        if (is_64bit || dest_ext || src_ext) {
            emitByte(code, buildRexPrefix(is_64bit, dest_ext, false, src_ext));
        }
        
        emitByte(code, X64Opcode::MOV_R_Rm);
        emitByte(code, buildModRM(0x3, dest & 0x7, src & 0x7));
    }
    
    void emitMovRegImm(std::vector<uint8_t>& code, uint32_t dest, int64_t imm, bool is_64bit) {
        bool dest_ext = needsRexForReg(dest);
        
        if (is_64bit || dest_ext) {
            emitByte(code, buildRexPrefix(is_64bit, false, false, dest_ext));
        }
        
        emitByte(code, X64Opcode::MOV_R64_I64 + (dest & 0x7));
        
        if (is_64bit) {
            emitQWord(code, imm);
        } else {
            emitDWord(code, static_cast<int32_t>(imm));
        }
    }
    
    void emitAluOpRegReg(std::vector<uint8_t>& code, uint8_t op, uint32_t dest, uint32_t src, bool is_64bit) {
        bool dest_ext = needsRexForReg(dest);
        bool src_ext = needsRexForReg(src);
        
        if (is_64bit || dest_ext || src_ext) {
            emitByte(code, buildRexPrefix(is_64bit, src_ext, false, dest_ext));
        }
        
        emitByte(code, op);
        emitByte(code, buildModRM(0x3, src & 0x7, dest & 0x7));
    }
    
    void emitAluOpRegImm(std::vector<uint8_t>& code, uint8_t, uint32_t dest, int32_t imm, bool is_64bit, uint8_t op_mod) {
        bool dest_ext = needsRexForReg(dest);
        
        if (is_64bit || dest_ext) {
            emitByte(code, buildRexPrefix(is_64bit, false, false, dest_ext));
        }
        
        int imm_size = 4;
        if (imm >= -128 && imm <= 127) {
            imm_size = 1;
        }
        
        if (imm_size == 1) {
            emitByte(code, 0x83);
        } else {
            emitByte(code, 0x81);
        }
        
        emitByte(code, buildModRM(0x3, op_mod, dest & 0x7));
        emitImm(code, imm, imm_size);
    }
    
    void emitLoad(std::vector<uint8_t>& code, uint32_t dest, uint32_t base, int32_t offset, int size, bool is_signed) {
        bool dest_ext = needsRexForReg(dest);
        bool base_ext = needsRexForReg(base);
        bool is_64bit = (size == 8);
        
        if (is_64bit || dest_ext || base_ext) {
            emitByte(code, buildRexPrefix(is_64bit, dest_ext, false, base_ext));
        }
        
        if (size == 1) {
            if (is_signed) {
                emitByte(code, 0x0F);
                emitByte(code, 0xBE);
            } else {
                emitByte(code, 0x0F);
                emitByte(code, 0xB6);
            }
        } else if (size == 2) {
            if (is_signed) {
                emitByte(code, 0x0F);
                emitByte(code, 0xBF);
            } else {
                emitByte(code, 0x0F);
                emitByte(code, 0xB7);
            }
        } else if (size == 4) {
            if (is_signed) {
                emitByte(code, 0x63);
            } else {
                emitByte(code, 0x8B);
            }
        } else {
            emitByte(code, 0x8B);
        }
        
        emitModRMWithDisp(code, dest & 0x7, base & 0x7, base_ext, offset);
    }
    
    void emitStore(std::vector<uint8_t>& code, uint32_t src, uint32_t base, int32_t offset, int size) {
        bool src_ext = needsRexForReg(src);
        bool base_ext = needsRexForReg(base);
        
        if (size == 1) {
            if (src_ext || base_ext) {
                emitByte(code, buildRexPrefix(false, src_ext, false, base_ext));
            }
            emitByte(code, 0x88);
            emitModRMWithDisp(code, src & 0x7, base & 0x7, base_ext, offset);
        } else if (size == 2) {
            emitByte(code, 0x66);
            if (src_ext || base_ext) {
                emitByte(code, buildRexPrefix(false, src_ext, false, base_ext));
            }
            emitByte(code, 0x89);
            emitModRMWithDisp(code, src & 0x7, base & 0x7, base_ext, offset);
        } else {
            if (src_ext || base_ext) {
                emitByte(code, buildRexPrefix(size == 8, src_ext, false, base_ext));
            }
            emitByte(code, 0x89);
            emitModRMWithDisp(code, src & 0x7, base & 0x7, base_ext, offset);
        }
    }
    
    void emitModRMWithDisp(std::vector<uint8_t>& code, uint8_t reg, uint8_t base, bool base_ext, int32_t disp) {
        if (base == X64Reg::RSP && !base_ext) {
            if (disp == 0) {
                emitByte(code, buildModRM(0x0, reg, 0x4));
                emitByte(code, buildSIB(0, 0x4, 0x4));
            } else if (disp >= -128 && disp <= 127) {
                emitByte(code, buildModRM(0x1, reg, 0x4));
                emitByte(code, buildSIB(0, 0x4, 0x4));
                emitByte(code, static_cast<int8_t>(disp));
            } else {
                emitByte(code, buildModRM(0x2, reg, 0x4));
                emitByte(code, buildSIB(0, 0x4, 0x4));
                emitDWord(code, disp);
            }
        } else if (base == X64Reg::RBP && !base_ext) {
            if (disp == 0) {
                emitByte(code, buildModRM(0x1, reg, 0x5));
                emitByte(code, 0);
            } else if (disp >= -128 && disp <= 127) {
                emitByte(code, buildModRM(0x1, reg, 0x5));
                emitByte(code, static_cast<int8_t>(disp));
            } else {
                emitByte(code, buildModRM(0x2, reg, 0x5));
                emitDWord(code, disp);
            }
        } else if (base_ext && (base == X64Reg::R12 || base == X64Reg::R13)) {
            uint8_t base_low = base & 0x7;
            if (base == X64Reg::R12) {
                if (disp == 0) {
                    emitByte(code, buildModRM(0x0, reg, 0x4));
                    emitByte(code, buildSIB(0, 0x4, 0x4));
                } else if (disp >= -128 && disp <= 127) {
                    emitByte(code, buildModRM(0x1, reg, 0x4));
                    emitByte(code, buildSIB(0, 0x4, 0x4));
                    emitByte(code, static_cast<int8_t>(disp));
                } else {
                    emitByte(code, buildModRM(0x2, reg, 0x4));
                    emitByte(code, buildSIB(0, 0x4, 0x4));
                    emitDWord(code, disp);
                }
            } else {
                if (disp >= -128 && disp <= 127) {
                    emitByte(code, buildModRM(0x1, reg, base_low));
                    emitByte(code, static_cast<int8_t>(disp));
                } else {
                    emitByte(code, buildModRM(0x2, reg, base_low));
                    emitDWord(code, disp);
                }
            }
        } else {
            uint8_t base_low = base & 0x7;
            if (disp == 0 && base_low != 0x5) {
                emitByte(code, buildModRM(0x0, reg, base_low));
            } else if (disp >= -128 && disp <= 127) {
                emitByte(code, buildModRM(0x1, reg, base_low));
                emitByte(code, static_cast<int8_t>(disp));
            } else {
                emitByte(code, buildModRM(0x2, reg, base_low));
                emitDWord(code, disp);
            }
        }
    }
    
    void emitShiftRegImm(std::vector<uint8_t>& code, uint32_t reg, uint8_t shift_type, uint8_t amount, bool is_64bit) {
        bool reg_ext = needsRexForReg(reg);
        
        if (is_64bit || reg_ext) {
            emitByte(code, buildRexPrefix(is_64bit, false, false, reg_ext));
        }
        
        emitByte(code, 0xC1);
        emitByte(code, buildModRM(0x3, shift_type, reg & 0x7));
        emitByte(code, amount);
    }
    
    void emitCmpRegReg(std::vector<uint8_t>& code, uint32_t reg1, uint32_t reg2, bool is_64bit) {
        emitAluOpRegReg(code, X64Opcode::CMP_Rm_R, reg1, reg2, is_64bit);
    }
    
    void emitJcc(std::vector<uint8_t>& code, uint8_t cond, int32_t offset) {
        if (offset >= -128 && offset <= 127) {
            emitByte(code, X64Opcode::JCC_REL8_O + cond);
            emitByte(code, static_cast<int8_t>(offset - 2));
        } else {
            emitByte(code, 0x0F);
            emitByte(code, X64Opcode::JCC_REL8_O + cond);
            emitDWord(code, offset - 6);
        }
    }
    
    void emitJmp(std::vector<uint8_t>& code, int32_t offset) {
        if (offset >= -128 && offset <= 127) {
            emitByte(code, X64Opcode::JMP_REL8);
            emitByte(code, static_cast<int8_t>(offset - 2));
        } else {
            emitByte(code, X64Opcode::JMP_REL32);
            emitDWord(code, offset - 5);
        }
    }
    
    void emitCall(std::vector<uint8_t>& code, int32_t offset) {
        emitByte(code, X64Opcode::CALL_REL32);
        emitDWord(code, offset - 5);
    }
    
    void emitPush(std::vector<uint8_t>& code, uint32_t reg) {
        bool reg_ext = needsRexForReg(reg);
        if (reg_ext) {
            emitByte(code, buildRexPrefix(false, false, false, true));
        }
        emitByte(code, X64Opcode::PUSH_R + (reg & 0x7));
    }
    
    void emitPop(std::vector<uint8_t>& code, uint32_t reg) {
        bool reg_ext = needsRexForReg(reg);
        if (reg_ext) {
            emitByte(code, buildRexPrefix(false, false, false, true));
        }
        emitByte(code, X64Opcode::POP_R + (reg & 0x7));
    }
    
    void emitLea(std::vector<uint8_t>& code, uint32_t dest, uint32_t base, int32_t offset, bool is_64bit) {
        bool dest_ext = needsRexForReg(dest);
        bool base_ext = needsRexForReg(base);
        
        if (is_64bit || dest_ext || base_ext) {
            emitByte(code, buildRexPrefix(is_64bit, dest_ext, false, base_ext));
        }
        
        emitByte(code, X64Opcode::LEA_R_M);
        emitModRMWithDisp(code, dest & 0x7, base & 0x7, base_ext, offset);
    }
    
    void emitImul(std::vector<uint8_t>& code, uint32_t dest, uint32_t src, bool is_64bit) {
        bool dest_ext = needsRexForReg(dest);
        bool src_ext = needsRexForReg(src);
        
        if (is_64bit || dest_ext || src_ext) {
            emitByte(code, buildRexPrefix(is_64bit, dest_ext, false, src_ext));
        }
        
        emitByte(code, 0x0F);
        emitByte(code, 0xAF);
        emitByte(code, buildModRM(0x3, dest & 0x7, src & 0x7));
    }
    
    void emitMul(std::vector<uint8_t>& code, uint32_t src, bool is_64bit, bool is_signed) {
        bool src_ext = needsRexForReg(src);
        
        if (is_64bit || src_ext) {
            emitByte(code, buildRexPrefix(is_64bit, false, false, src_ext));
        }
        
        if (is_signed) {
            emitByte(code, 0xF7);
            emitByte(code, buildModRM(0x3, 0x5, src & 0x7));
        } else {
            emitByte(code, 0xF7);
            emitByte(code, buildModRM(0x3, 0x4, src & 0x7));
        }
    }
    
    void emitDiv(std::vector<uint8_t>& code, uint32_t src, bool is_64bit, bool is_signed) {
        bool src_ext = needsRexForReg(src);
        
        if (is_64bit || src_ext) {
            emitByte(code, buildRexPrefix(is_64bit, false, false, src_ext));
        }
        
        if (is_signed) {
            emitByte(code, 0xF7);
            emitByte(code, buildModRM(0x3, 0x7, src & 0x7));
        } else {
            emitByte(code, 0xF7);
            emitByte(code, buildModRM(0x3, 0x6, src & 0x7));
        }
    }
    
    void emitCqo(std::vector<uint8_t>& code, bool is_64bit) {
        if (is_64bit) {
            emitByte(code, buildRexPrefix(true, false, false, false));
        }
        emitByte(code, 0x99);
    }
    
    std::vector<X64Instruction> encodeIntegerALU(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        x64_inst.is_branch = false;
        x64_inst.is_call = false;
        
        uint32_t rd = mapReg(inst.rd);
        uint32_t rs1 = mapReg(inst.rs1);
        uint32_t rs2 = mapReg(inst.rs2);
        bool is_64bit = inst.is_64bit;
        
        if (inst.mnemonic == "add" || inst.mnemonic == "addw") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.rd == inst.rs1) {
                emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, is_64bit, 0x0);
            } else if (inst.rd == inst.rs2) {
                emitAluOpRegReg(x64_inst.bytes, X64Opcode::ADD_Rm_R, rd, rs1, is_64bit);
            } else {
                emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                emitAluOpRegReg(x64_inst.bytes, X64Opcode::ADD_Rm_R, rd, rs2, is_64bit);
            }
        } else if (inst.mnemonic == "addi" || inst.mnemonic == "addiw") {
            if (inst.rd == 0) {
                return result;
            }
            bool use_64bit = (inst.mnemonic == "addi") && (is_64bit || (inst.rs1 == 2) || (inst.rd == 2));
            bool use_32bit = (inst.mnemonic == "addiw");
            if (inst.rs1 == 0) {
                emitMovRegImm(x64_inst.bytes, rd, inst.imm, use_64bit);
            } else if (inst.rd == inst.rs1) {
                if (use_32bit) {
                    emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, false, 0x0);
                } else {
                    emitAluOpRegImm(x64_inst.bytes, 0x81, rd, inst.imm, use_64bit, 0x0);
                }
            } else if (inst.rs1 == 2 && inst.imm != 0) {
                emitLea(x64_inst.bytes, rd, rs1, inst.imm, use_64bit);
            } else {
                emitMovRegReg(x64_inst.bytes, rd, rs1, use_64bit);
                emitAluOpRegImm(x64_inst.bytes, 0x81, rd, inst.imm, use_64bit, 0x0);
            }
        } else if (inst.mnemonic == "sub" || inst.mnemonic == "subw") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.rd == inst.rs1) {
                emitAluOpRegImm(x64_inst.bytes, 0x83, rd, -inst.imm, is_64bit, 0x5);
            } else {
                emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                emitAluOpRegReg(x64_inst.bytes, X64Opcode::SUB_Rm_R, rd, rs2, is_64bit);
            }
        } else if (inst.mnemonic == "and" || inst.mnemonic == "andi") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.type == InstructionType::I_TYPE) {
                if (inst.rd == inst.rs1) {
                    emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, is_64bit, 0x4);
                } else {
                    emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                    emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, is_64bit, 0x4);
                }
            } else {
                if (inst.rd == inst.rs1) {
                    emitAluOpRegReg(x64_inst.bytes, X64Opcode::AND_Rm_R, rd, rs2, is_64bit);
                } else {
                    emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                    emitAluOpRegReg(x64_inst.bytes, X64Opcode::AND_Rm_R, rd, rs2, is_64bit);
                }
            }
        } else if (inst.mnemonic == "or" || inst.mnemonic == "ori") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.type == InstructionType::I_TYPE) {
                if (inst.rd == inst.rs1) {
                    emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, is_64bit, 0x1);
                } else {
                    emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                    emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, is_64bit, 0x1);
                }
            } else {
                if (inst.rd == inst.rs1) {
                    emitAluOpRegReg(x64_inst.bytes, X64Opcode::OR_Rm_R, rd, rs2, is_64bit);
                } else {
                    emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                    emitAluOpRegReg(x64_inst.bytes, X64Opcode::OR_Rm_R, rd, rs2, is_64bit);
                }
            }
        } else if (inst.mnemonic == "xor" || inst.mnemonic == "xori") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.type == InstructionType::I_TYPE) {
                if (inst.rd == inst.rs1) {
                    emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, is_64bit, 0x6);
                } else {
                    emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                    emitAluOpRegImm(x64_inst.bytes, 0x83, rd, inst.imm, is_64bit, 0x6);
                }
            } else {
                if (inst.rd == inst.rs1) {
                    emitAluOpRegReg(x64_inst.bytes, X64Opcode::XOR_Rm_R, rd, rs2, is_64bit);
                } else {
                    emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
                    emitAluOpRegReg(x64_inst.bytes, X64Opcode::XOR_Rm_R, rd, rs2, is_64bit);
                }
            }
        } else if (inst.mnemonic == "sll" || inst.mnemonic == "slli" || inst.mnemonic == "sllw" || inst.mnemonic == "slliw") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.rd != inst.rs1) {
                emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
            }
            uint8_t shift_amount = inst.type == InstructionType::I_TYPE ? inst.imm : 0;
            if (inst.type == InstructionType::R_TYPE) {
                emitMovRegReg(x64_inst.bytes, X64Reg::RCX, rs2, is_64bit);
                if (is_64bit) {
                    emitByte(x64_inst.bytes, buildRexPrefix(true, false, false, needsRexForReg(rd)));
                }
                emitByte(x64_inst.bytes, 0xD3);
                emitByte(x64_inst.bytes, buildModRM(0x3, 0x4, rd & 0x7));
            } else {
                emitShiftRegImm(x64_inst.bytes, rd, 0x4, shift_amount, is_64bit);
            }
        } else if (inst.mnemonic == "srl" || inst.mnemonic == "srli" || inst.mnemonic == "srlw" || inst.mnemonic == "srliw") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.rd != inst.rs1) {
                emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
            }
            uint8_t shift_amount = inst.type == InstructionType::I_TYPE ? inst.imm : 0;
            if (inst.type == InstructionType::R_TYPE) {
                emitMovRegReg(x64_inst.bytes, X64Reg::RCX, rs2, is_64bit);
                if (is_64bit) {
                    emitByte(x64_inst.bytes, buildRexPrefix(true, false, false, needsRexForReg(rd)));
                }
                emitByte(x64_inst.bytes, 0xD3);
                emitByte(x64_inst.bytes, buildModRM(0x3, 0x5, rd & 0x7));
            } else {
                emitShiftRegImm(x64_inst.bytes, rd, 0x5, shift_amount, is_64bit);
            }
        } else if (inst.mnemonic == "sra" || inst.mnemonic == "srai" || inst.mnemonic == "sraw" || inst.mnemonic == "sraiw") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.rd != inst.rs1) {
                emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
            }
            uint8_t shift_amount = inst.type == InstructionType::I_TYPE ? inst.imm : 0;
            if (inst.type == InstructionType::R_TYPE) {
                emitMovRegReg(x64_inst.bytes, X64Reg::RCX, rs2, is_64bit);
                if (is_64bit) {
                    emitByte(x64_inst.bytes, buildRexPrefix(true, false, false, needsRexForReg(rd)));
                }
                emitByte(x64_inst.bytes, 0xD3);
                emitByte(x64_inst.bytes, buildModRM(0x3, 0x7, rd & 0x7));
            } else {
                emitShiftRegImm(x64_inst.bytes, rd, 0x7, shift_amount, is_64bit);
            }
        } else if (inst.mnemonic == "slt" || inst.mnemonic == "slti") {
            if (inst.rd == 0) {
                return result;
            }
            emitCmpRegReg(x64_inst.bytes, rs1, rs2, is_64bit);
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x9C);
            emitByte(x64_inst.bytes, buildModRM(0x3, 0x0, rd & 0x7));
            if (needsRexForReg(rd)) {
                x64_inst.bytes.insert(x64_inst.bytes.begin() + x64_inst.bytes.size() - 4, buildRexPrefix(false, false, false, true));
            }
        } else if (inst.mnemonic == "sltu" || inst.mnemonic == "sltiu") {
            if (inst.rd == 0) {
                return result;
            }
            emitCmpRegReg(x64_inst.bytes, rs1, rs2, is_64bit);
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x92);
            emitByte(x64_inst.bytes, buildModRM(0x3, 0x0, rd & 0x7));
            if (needsRexForReg(rd)) {
                x64_inst.bytes.insert(x64_inst.bytes.begin() + x64_inst.bytes.size() - 4, buildRexPrefix(false, false, false, true));
            }
        } else if (inst.mnemonic == "lui") {
            if (inst.rd == 0) {
                return result;
            }
            emitMovRegImm(x64_inst.bytes, rd, inst.imm, is_64bit);
        } else if (inst.mnemonic == "auipc") {
            if (inst.rd == 0) {
                return result;
            }
            emitLea(x64_inst.bytes, rd, X64Reg::RIP, inst.imm, is_64bit);
        } else if (inst.mnemonic == "ecall") {
            emitByte(x64_inst.bytes, 0x44);
            emitByte(x64_inst.bytes, 0x89);
            emitByte(x64_inst.bytes, 0xEA);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x83);
            emitByte(x64_inst.bytes, 0xEC);
            emitByte(x64_inst.bytes, 0x10);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x89);
            emitByte(x64_inst.bytes, 0x04);
            emitByte(x64_inst.bytes, 0x24);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x89);
            emitByte(x64_inst.bytes, 0x4C);
            emitByte(x64_inst.bytes, 0x24);
            emitByte(x64_inst.bytes, 0x08);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x83);
            emitByte(x64_inst.bytes, 0xF9);
            emitByte(x64_inst.bytes, 0x40);
            
            emitByte(x64_inst.bytes, 0x75);
            emitByte(x64_inst.bytes, 0x07);
            
            emitByte(x64_inst.bytes, 0xB8);
            emitByte(x64_inst.bytes, 0x01);
            emitByte(x64_inst.bytes, 0x00);
            emitByte(x64_inst.bytes, 0x00);
            emitByte(x64_inst.bytes, 0x00);
            emitByte(x64_inst.bytes, 0xEB);
            emitByte(x64_inst.bytes, 0x10);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x83);
            emitByte(x64_inst.bytes, 0xF9);
            emitByte(x64_inst.bytes, 0x5D);
            
            emitByte(x64_inst.bytes, 0x75);
            emitByte(x64_inst.bytes, 0x07);
            
            emitByte(x64_inst.bytes, 0xB8);
            emitByte(x64_inst.bytes, 0x3C);
            emitByte(x64_inst.bytes, 0x00);
            emitByte(x64_inst.bytes, 0x00);
            emitByte(x64_inst.bytes, 0x00);
            emitByte(x64_inst.bytes, 0xEB);
            emitByte(x64_inst.bytes, 0x03);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x8B);
            emitByte(x64_inst.bytes, 0xC1);
            
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x05);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x8B);
            emitByte(x64_inst.bytes, 0x04);
            emitByte(x64_inst.bytes, 0x24);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x8B);
            emitByte(x64_inst.bytes, 0x4C);
            emitByte(x64_inst.bytes, 0x24);
            emitByte(x64_inst.bytes, 0x08);
            
            emitByte(x64_inst.bytes, 0x48);
            emitByte(x64_inst.bytes, 0x83);
            emitByte(x64_inst.bytes, 0xC4);
            emitByte(x64_inst.bytes, 0x10);
        } else if (inst.mnemonic == "ebreak") {
            emitByte(x64_inst.bytes, 0xCC);
        }
        
        result.push_back(x64_inst);
        return result;
    }
    
    std::vector<X64Instruction> encodeLoadStore(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        x64_inst.is_branch = false;
        x64_inst.is_call = false;
        
        uint32_t rd = mapReg(inst.rd);
        uint32_t rs1 = mapReg(inst.rs1);
        uint32_t rs2 = mapReg(inst.rs2);
        int32_t offset = inst.imm;
        
        if (inst.mnemonic == "lb") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, offset, 1, true);
        } else if (inst.mnemonic == "lh") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, offset, 2, true);
        } else if (inst.mnemonic == "lw") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, offset, 4, true);
        } else if (inst.mnemonic == "ld") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, offset, 8, true);
        } else if (inst.mnemonic == "lbu") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, offset, 1, false);
        } else if (inst.mnemonic == "lhu") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, offset, 2, false);
        } else if (inst.mnemonic == "lwu") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, offset, 4, false);
        } else if (inst.mnemonic == "sb") {
            emitStore(x64_inst.bytes, rs2, rs1, offset, 1);
        } else if (inst.mnemonic == "sh") {
            emitStore(x64_inst.bytes, rs2, rs1, offset, 2);
        } else if (inst.mnemonic == "sw") {
            emitStore(x64_inst.bytes, rs2, rs1, offset, 4);
        } else if (inst.mnemonic == "sd") {
            emitStore(x64_inst.bytes, rs2, rs1, offset, 8);
        }
        
        result.push_back(x64_inst);
        return result;
    }
    
    std::vector<X64Instruction> encodeBranch(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        x64_inst.is_branch = true;
        x64_inst.is_call = false;
        x64_inst.branch_offset = inst.imm;
        
        uint32_t rs1 = mapReg(inst.rs1);
        uint32_t rs2 = mapReg(inst.rs2);
        bool is_64bit = inst.is_64bit;
        
        emitCmpRegReg(x64_inst.bytes, rs1, rs2, is_64bit);
        
        uint8_t cond = 0;
        if (inst.mnemonic == "beq") {
            cond = 0x4;
        } else if (inst.mnemonic == "bne") {
            cond = 0x5;
        } else if (inst.mnemonic == "blt") {
            cond = 0xC;
        } else if (inst.mnemonic == "bge") {
            cond = 0xD;
        } else if (inst.mnemonic == "bltu") {
            cond = 0x2;
        } else if (inst.mnemonic == "bgeu") {
            cond = 0x3;
        }
        
        emitByte(x64_inst.bytes, 0x0F);
        emitByte(x64_inst.bytes, 0x80 + cond);
        emitDWord(x64_inst.bytes, 0);
        
        x64_inst.branch_source_offset = x64_inst.bytes.size() - 4;
        
        result.push_back(x64_inst);
        return result;
    }
    
    std::vector<X64Instruction> encodeJump(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        
        uint32_t rs1 = mapReg(inst.rs1);
        
        if (inst.mnemonic == "jal") {
            x64_inst.is_branch = true;
            x64_inst.is_call = (inst.rd != 0);
            x64_inst.branch_offset = inst.imm;
            
            if (inst.rd != 0) {
                emitByte(x64_inst.bytes, 0xE8);
                emitDWord(x64_inst.bytes, 0);
                x64_inst.branch_source_offset = x64_inst.bytes.size() - 4;
            } else {
                emitByte(x64_inst.bytes, 0xE9);
                emitDWord(x64_inst.bytes, 0);
                x64_inst.branch_source_offset = x64_inst.bytes.size() - 4;
            }
        } else if (inst.mnemonic == "jalr") {
            x64_inst.is_branch = true;
            x64_inst.is_call = (inst.rd != 0);
            x64_inst.branch_offset = 0;
            
            if (inst.rd == 0 && inst.rs1 == 1 && inst.imm == 0) {
                emitByte(x64_inst.bytes, 0xC3);
            } else if (inst.rd != 0) {
                if (inst.imm != 0) {
                    emitByte(x64_inst.bytes, 0xFF);
                    emitByte(x64_inst.bytes, buildModRM(0x1, 0x2, rs1 & 0x7));
                    emitByte(x64_inst.bytes, static_cast<int8_t>(inst.imm));
                } else {
                    emitByte(x64_inst.bytes, 0xFF);
                    emitByte(x64_inst.bytes, buildModRM(0x0, 0x2, rs1 & 0x7));
                }
            } else {
                if (inst.imm != 0) {
                    emitByte(x64_inst.bytes, 0xFF);
                    emitByte(x64_inst.bytes, buildModRM(0x1, 0x4, rs1 & 0x7));
                    emitByte(x64_inst.bytes, static_cast<int8_t>(inst.imm));
                } else {
                    emitByte(x64_inst.bytes, 0xFF);
                    emitByte(x64_inst.bytes, buildModRM(0x0, 0x4, rs1 & 0x7));
                }
            }
            
            x64_inst.branch_source_offset = 0;
        }
        
        result.push_back(x64_inst);
        return result;
    }
    
    std::vector<X64Instruction> encodeMulDiv(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        x64_inst.is_branch = false;
        x64_inst.is_call = false;
        
        uint32_t rd = mapReg(inst.rd);
        uint32_t rs1 = mapReg(inst.rs1);
        uint32_t rs2 = mapReg(inst.rs2);
        bool is_64bit = inst.is_64bit;
        
        if (inst.mnemonic == "mul" || inst.mnemonic == "mulw") {
            if (inst.rd == 0) {
                return result;
            }
            if (inst.rd != inst.rs1) {
                emitMovRegReg(x64_inst.bytes, rd, rs1, is_64bit);
            }
            emitImul(x64_inst.bytes, rd, rs2, is_64bit);
        } else if (inst.mnemonic == "mulh") {
            if (inst.rd == 0) {
                return result;
            }
            emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs1, is_64bit);
            emitMul(x64_inst.bytes, rs2, is_64bit, true);
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RDX, is_64bit);
        } else if (inst.mnemonic == "mulhu") {
            if (inst.rd == 0) {
                return result;
            }
            emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs1, is_64bit);
            emitMul(x64_inst.bytes, rs2, is_64bit, false);
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RDX, is_64bit);
        } else if (inst.mnemonic == "mulhsu") {
            if (inst.rd == 0) {
                return result;
            }
            emitPush(x64_inst.bytes, rs2);
            emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs1, is_64bit);
            emitCqo(x64_inst.bytes, is_64bit);
            emitPop(x64_inst.bytes, rs2);
            emitMul(x64_inst.bytes, rs2, is_64bit, false);
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RDX, is_64bit);
        } else if (inst.mnemonic == "div" || inst.mnemonic == "divw") {
            if (inst.rd == 0) {
                return result;
            }
            emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs1, is_64bit);
            emitCqo(x64_inst.bytes, is_64bit);
            emitDiv(x64_inst.bytes, rs2, is_64bit, true);
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RAX, is_64bit);
        } else if (inst.mnemonic == "divu" || inst.mnemonic == "divuw") {
            if (inst.rd == 0) {
                return result;
            }
            emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs1, is_64bit);
            if (is_64bit) {
                emitByte(x64_inst.bytes, 0x31);
                emitByte(x64_inst.bytes, 0xD2);
            } else {
                emitByte(x64_inst.bytes, 0x31);
                emitByte(x64_inst.bytes, 0xD2);
            }
            emitDiv(x64_inst.bytes, rs2, is_64bit, false);
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RAX, is_64bit);
        } else if (inst.mnemonic == "rem" || inst.mnemonic == "remw") {
            if (inst.rd == 0) {
                return result;
            }
            emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs1, is_64bit);
            emitCqo(x64_inst.bytes, is_64bit);
            emitDiv(x64_inst.bytes, rs2, is_64bit, true);
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RDX, is_64bit);
        } else if (inst.mnemonic == "remu" || inst.mnemonic == "remuw") {
            if (inst.rd == 0) {
                return result;
            }
            emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs1, is_64bit);
            if (is_64bit) {
                emitByte(x64_inst.bytes, 0x31);
                emitByte(x64_inst.bytes, 0xD2);
            } else {
                emitByte(x64_inst.bytes, 0x31);
                emitByte(x64_inst.bytes, 0xD2);
            }
            emitDiv(x64_inst.bytes, rs2, is_64bit, false);
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RDX, is_64bit);
        }
        
        result.push_back(x64_inst);
        return result;
    }
    
    std::vector<X64Instruction> encodeAtomic(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        x64_inst.is_branch = false;
        x64_inst.is_call = false;
        
        uint32_t rd = mapReg(inst.rd);
        uint32_t rs1 = mapReg(inst.rs1);
        uint32_t rs2 = mapReg(inst.rs2);
        bool is_64bit = inst.is_64bit;
        
        if (inst.mnemonic == "lr.w" || inst.mnemonic == "lr.d") {
            if (inst.rd == 0) {
                return result;
            }
            emitLoad(x64_inst.bytes, rd, rs1, 0, is_64bit ? 8 : 4, true);
        } else if (inst.mnemonic == "sc.w" || inst.mnemonic == "sc.d") {
            emitMovRegImm(x64_inst.bytes, rd, 0, is_64bit);
            emitByte(x64_inst.bytes, X64Opcode::LOCK_PREFIX);
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0xB1);
            emitByte(x64_inst.bytes, buildModRM(0x0, rs2 & 0x7, rs1 & 0x7));
            if (needsRexForReg(rs1) || needsRexForReg(rs2) || is_64bit) {
                x64_inst.bytes.insert(x64_inst.bytes.end() - 4, buildRexPrefix(is_64bit, needsRexForReg(rs2), false, needsRexForReg(rs1)));
            }
        } else if (inst.mnemonic == "amoswap.w" || inst.mnemonic == "amoswap.d") {
            if (inst.rd == 0) {
                return result;
            }
            emitByte(x64_inst.bytes, X64Opcode::LOCK_PREFIX);
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0xC8);
            emitByte(x64_inst.bytes, buildModRM(0x0, rs2 & 0x7, rs1 & 0x7));
            if (needsRexForReg(rs1) || needsRexForReg(rs2) || is_64bit) {
                x64_inst.bytes.insert(x64_inst.bytes.end() - 4, buildRexPrefix(is_64bit, needsRexForReg(rs2), false, needsRexForReg(rs1)));
            }
            emitMovRegReg(x64_inst.bytes, rd, X64Reg::RAX, is_64bit);
        } else if (inst.mnemonic == "amoadd.w" || inst.mnemonic == "amoadd.d") {
            if (inst.rd == 0) {
                emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs2, is_64bit);
            } else {
                emitMovRegReg(x64_inst.bytes, rd, rs2, is_64bit);
            }
            emitByte(x64_inst.bytes, X64Opcode::LOCK_PREFIX);
            if (is_64bit || needsRexForReg(rs1) || needsRexForReg(rd)) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, needsRexForReg(rd), false, needsRexForReg(rs1)));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0xC1);
            emitByte(x64_inst.bytes, buildModRM(0x0, (inst.rd == 0 ? X64Reg::RAX : rd) & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "amoxor.w" || inst.mnemonic == "amoxor.d") {
            if (inst.rd == 0) {
                emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs2, is_64bit);
            } else {
                emitMovRegReg(x64_inst.bytes, rd, rs2, is_64bit);
            }
            emitByte(x64_inst.bytes, X64Opcode::LOCK_PREFIX);
            if (is_64bit || needsRexForReg(rs1) || needsRexForReg(rd)) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, needsRexForReg(rd), false, needsRexForReg(rs1)));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x31);
            emitByte(x64_inst.bytes, buildModRM(0x0, (inst.rd == 0 ? X64Reg::RAX : rd) & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "amoand.w" || inst.mnemonic == "amoand.d") {
            if (inst.rd == 0) {
                emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs2, is_64bit);
            } else {
                emitMovRegReg(x64_inst.bytes, rd, rs2, is_64bit);
            }
            emitByte(x64_inst.bytes, X64Opcode::LOCK_PREFIX);
            if (is_64bit || needsRexForReg(rs1) || needsRexForReg(rd)) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, needsRexForReg(rd), false, needsRexForReg(rs1)));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x21);
            emitByte(x64_inst.bytes, buildModRM(0x0, (inst.rd == 0 ? X64Reg::RAX : rd) & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "amoor.w" || inst.mnemonic == "amoor.d") {
            if (inst.rd == 0) {
                emitMovRegReg(x64_inst.bytes, X64Reg::RAX, rs2, is_64bit);
            } else {
                emitMovRegReg(x64_inst.bytes, rd, rs2, is_64bit);
            }
            emitByte(x64_inst.bytes, X64Opcode::LOCK_PREFIX);
            if (is_64bit || needsRexForReg(rs1) || needsRexForReg(rd)) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, needsRexForReg(rd), false, needsRexForReg(rs1)));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x09);
            emitByte(x64_inst.bytes, buildModRM(0x0, (inst.rd == 0 ? X64Reg::RAX : rd) & 0x7, rs1 & 0x7));
        }
        
        result.push_back(x64_inst);
        return result;
    }
    
    std::vector<X64Instruction> encodeFloat(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        x64_inst.is_branch = false;
        x64_inst.is_call = false;
        
        uint32_t rd = inst.rd;
        uint32_t rs1 = inst.rs1;
        uint32_t rs2 = inst.rs2;
        
        if (inst.mnemonic == "fadd.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x58);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fsub.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x5C);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fmul.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x59);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fdiv.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x5E);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fsqrt.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            if (rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x51);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fadd.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x58);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fsub.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x5C);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fmul.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x59);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fdiv.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rd_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x5E);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs2 & 0x7));
        } else if (inst.mnemonic == "fsqrt.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            if (rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x51);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fmv.s" || inst.mnemonic == "fsgnj.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            if (rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x10);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fmv.d" || inst.mnemonic == "fsgnj.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            if (rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x10);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "feq.s" || inst.mnemonic == "flt.s" || inst.mnemonic == "fle.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rs1_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rs1_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x2E);
            emitByte(x64_inst.bytes, buildModRM(0x3, rs1 & 0x7, rs2 & 0x7));
            
            uint8_t setcc = 0x94;
            if (inst.mnemonic == "flt.s") setcc = 0x9C;
            else if (inst.mnemonic == "fle.s") setcc = 0x9E;
            
            if (rd_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, false, false, rd_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, setcc);
            emitByte(x64_inst.bytes, buildModRM(0x3, 0x0, rd & 0x7));
        } else if (inst.mnemonic == "feq.d" || inst.mnemonic == "flt.d" || inst.mnemonic == "fle.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool rs2_ext = rs2 >= 8;
            if (rs1_ext || rs2_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rs1_ext, false, rs2_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x2E);
            emitByte(x64_inst.bytes, buildModRM(0x3, rs1 & 0x7, rs2 & 0x7));
            
            uint8_t setcc = 0x94;
            if (inst.mnemonic == "flt.d") setcc = 0x9C;
            else if (inst.mnemonic == "fle.d") setcc = 0x9E;
            
            if (rd_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, false, false, rd_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, setcc);
            emitByte(x64_inst.bytes, buildModRM(0x3, 0x0, rd & 0x7));
        } else if (inst.mnemonic == "fcvt.s.w" || inst.mnemonic == "fcvt.s.wu" || 
                   inst.mnemonic == "fcvt.s.l" || inst.mnemonic == "fcvt.s.lu") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool is_64bit = (inst.mnemonic == "fcvt.s.l" || inst.mnemonic == "fcvt.s.lu");
            if (is_64bit || rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x2A);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fcvt.d.w" || inst.mnemonic == "fcvt.d.wu" ||
                   inst.mnemonic == "fcvt.d.l" || inst.mnemonic == "fcvt.d.lu") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool is_64bit = (inst.mnemonic == "fcvt.d.l" || inst.mnemonic == "fcvt.d.lu");
            if (is_64bit || rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x2A);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fcvt.w.s" || inst.mnemonic == "fcvt.wu.s" ||
                   inst.mnemonic == "fcvt.l.s" || inst.mnemonic == "fcvt.lu.s") {
            emitByte(x64_inst.bytes, 0xF3);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool is_64bit = (inst.mnemonic == "fcvt.l.s" || inst.mnemonic == "fcvt.lu.s");
            if (is_64bit || rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x2C);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fcvt.w.d" || inst.mnemonic == "fcvt.wu.d" ||
                   inst.mnemonic == "fcvt.l.d" || inst.mnemonic == "fcvt.lu.d") {
            emitByte(x64_inst.bytes, 0xF2);
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool is_64bit = (inst.mnemonic == "fcvt.l.d" || inst.mnemonic == "fcvt.lu.d");
            if (is_64bit || rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, rd_ext, false, rs1_ext));
            }
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x2C);
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fmv.x.w" || inst.mnemonic == "fmv.x.d") {
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool is_64bit = (inst.mnemonic == "fmv.x.d");
            if (is_64bit || rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, rd_ext, false, rs1_ext));
            }
            if (inst.mnemonic == "fmv.x.w") {
                emitByte(x64_inst.bytes, 0x0F);
                emitByte(x64_inst.bytes, 0x6E);
            } else {
                emitByte(x64_inst.bytes, 0x48);
                emitByte(x64_inst.bytes, 0x0F);
                emitByte(x64_inst.bytes, 0x6E);
            }
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "fmv.w.x" || inst.mnemonic == "fmv.d.x") {
            bool rd_ext = rd >= 8;
            bool rs1_ext = rs1 >= 8;
            bool is_64bit = (inst.mnemonic == "fmv.d.x");
            if (is_64bit || rd_ext || rs1_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(is_64bit, rd_ext, false, rs1_ext));
            }
            if (inst.mnemonic == "fmv.w.x") {
                emitByte(x64_inst.bytes, 0x0F);
                emitByte(x64_inst.bytes, 0x6E);
            } else {
                emitByte(x64_inst.bytes, 0x48);
                emitByte(x64_inst.bytes, 0x0F);
                emitByte(x64_inst.bytes, 0x6E);
            }
            emitByte(x64_inst.bytes, buildModRM(0x3, rd & 0x7, rs1 & 0x7));
        } else if (inst.mnemonic == "flw" || inst.mnemonic == "fld") {
            uint32_t base = mapReg(inst.rs1);
            int32_t offset = inst.imm;
            bool base_ext = needsRexForReg(base);
            bool rd_ext = rd >= 8;
            
            if (inst.mnemonic == "flw") {
                emitByte(x64_inst.bytes, 0xF3);
            } else {
                emitByte(x64_inst.bytes, 0xF2);
            }
            
            if (rd_ext || base_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rd_ext, false, base_ext));
            }
            
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x10);
            emitModRMWithDisp(x64_inst.bytes, rd & 0x7, base & 0x7, base_ext, offset);
        } else if (inst.mnemonic == "fsw" || inst.mnemonic == "fsd") {
            uint32_t base = mapReg(inst.rs1);
            int32_t offset = inst.imm;
            bool base_ext = needsRexForReg(base);
            bool rs2_ext = rs2 >= 8;
            
            if (inst.mnemonic == "fsw") {
                emitByte(x64_inst.bytes, 0xF3);
            } else {
                emitByte(x64_inst.bytes, 0xF2);
            }
            
            if (rs2_ext || base_ext) {
                emitByte(x64_inst.bytes, buildRexPrefix(false, rs2_ext, false, base_ext));
            }
            
            emitByte(x64_inst.bytes, 0x0F);
            emitByte(x64_inst.bytes, 0x11);
            emitModRMWithDisp(x64_inst.bytes, rs2 & 0x7, base & 0x7, base_ext, offset);
        }
        
        result.push_back(x64_inst);
        return result;
    }
    
    std::vector<X64Instruction> encodeCompressed(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        X64Instruction x64_inst;
        x64_inst.is_branch = false;
        x64_inst.is_call = false;
        
        std::string mnemonic = toLower(inst.mnemonic);
        
        if (mnemonic == "c_nop") {
            return result;
        }
        
        if (mnemonic == "c_addi4spn") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "addi";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            expanded.rs1 = 2;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_addi" || mnemonic == "c_li") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "addi";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_addi16sp") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "addi";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            expanded.rd = 2;
            expanded.rs1 = 2;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_addiw") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "addiw";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_lui") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "lui";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::U_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_slli") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "slli";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_srli") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "srli";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_srai") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "srai";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_andi") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "andi";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_sub") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "sub";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::R_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_xor") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "xor";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::R_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_or") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "or";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::R_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_and") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "and";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::R_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_mv") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "add";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::R_TYPE;
            expanded.rs1 = 0;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_add") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "add";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::R_TYPE;
            return encodeIntegerALU(expanded);
        }
        
        if (mnemonic == "c_lw" || mnemonic == "c_lwsp") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "lw";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            return encodeLoadStore(expanded);
        }
        
        if (mnemonic == "c_ld" || mnemonic == "c_ldsp") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "ld";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            expanded.is_64bit = true;
            return encodeLoadStore(expanded);
        }
        
        if (mnemonic == "c_sw" || mnemonic == "c_swsp") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "sw";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::S_TYPE;
            return encodeLoadStore(expanded);
        }
        
        if (mnemonic == "c_sd" || mnemonic == "c_sdsp") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "sd";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::S_TYPE;
            expanded.is_64bit = true;
            return encodeLoadStore(expanded);
        }
        
        if (mnemonic == "c_j") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "jal";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::J_TYPE;
            expanded.rd = 0;
            return encodeJump(expanded);
        }
        
        if (mnemonic == "c_jal") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "jal";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::J_TYPE;
            expanded.rd = 1;
            return encodeJump(expanded);
        }
        
        if (mnemonic == "c_jr") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "jalr";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            expanded.rd = 0;
            expanded.imm = 0;
            return encodeJump(expanded);
        }
        
        if (mnemonic == "c_jalr") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "jalr";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::I_TYPE;
            expanded.rd = 1;
            expanded.imm = 0;
            return encodeJump(expanded);
        }
        
        if (mnemonic == "c_beqz") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "beq";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::B_TYPE;
            expanded.rs2 = 0;
            return encodeBranch(expanded);
        }
        
        if (mnemonic == "c_bnez") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "bne";
            expanded.extension = ExtensionType::RV64I;
            expanded.type = InstructionType::B_TYPE;
            expanded.rs2 = 0;
            return encodeBranch(expanded);
        }
        
        if (mnemonic == "c_ebreak") {
            RiscvInstruction expanded = inst;
            expanded.mnemonic = "ebreak";
            expanded.extension = ExtensionType::RV64I;
            return encodeIntegerALU(expanded);
        }
        
        return result;
    }
    
    std::string toLower(const std::string& str) const {
        std::string result = str;
        for (char& c : result) {
            c = std::tolower(c);
        }
        return result;
    }
    
    std::vector<X64Instruction> encode(const RiscvInstruction& inst) {
        std::vector<X64Instruction> result;
        
        if (!inst.valid) {
            return result;
        }
        
        RiscvInstruction inst_lower = inst;
        inst_lower.mnemonic = toLower(inst.mnemonic);
        
        if (inst_lower.extension == ExtensionType::RV64I) {
            if (inst_lower.mnemonic.substr(0, 1) == "b" || inst_lower.mnemonic == "jal" || inst_lower.mnemonic == "jalr") {
                if (inst_lower.mnemonic == "jal" || inst_lower.mnemonic == "jalr") {
                    return encodeJump(inst_lower);
                }
                return encodeBranch(inst_lower);
            }
            if (inst_lower.mnemonic.substr(0, 1) == "l") {
                return encodeLoadStore(inst_lower);
            }
            if (inst_lower.mnemonic.substr(0, 1) == "s" && inst_lower.mnemonic != "slli" && inst_lower.mnemonic != "slliw" &&
                inst_lower.mnemonic != "srli" && inst_lower.mnemonic != "srliw" &&
                inst_lower.mnemonic != "srai" && inst_lower.mnemonic != "sraiw" &&
                inst_lower.mnemonic != "slt" && inst_lower.mnemonic != "slti" && inst_lower.mnemonic != "sltiu" && inst_lower.mnemonic != "sltu") {
                return encodeLoadStore(inst_lower);
            }
            return encodeIntegerALU(inst_lower);
        }
        
        if (inst_lower.extension == ExtensionType::RV64M) {
            return encodeMulDiv(inst_lower);
        }
        
        if (inst_lower.extension == ExtensionType::RV64A) {
            return encodeAtomic(inst_lower);
        }
        
        if (inst_lower.extension == ExtensionType::RV64F || inst_lower.extension == ExtensionType::RV64D) {
            return encodeFloat(inst_lower);
        }
        
        if (inst_lower.extension == ExtensionType::RV64C) {
            return encodeCompressed(inst_lower);
        }
        
        return result;
    }
};

X64Encoder::X64Encoder() : pImpl(new Impl()) {}

X64Encoder::~X64Encoder() {
    delete pImpl;
}

std::vector<X64Instruction> X64Encoder::encode(const RiscvInstruction& riscv_inst) {
    return pImpl->encode(riscv_inst);
}

void X64Encoder::setRegisterMapping(const std::array<uint32_t, 32>& mapping) {
    pImpl->reg_mapping = mapping;
}

void X64Encoder::setStackPointer(uint32_t sp_reg) {
    pImpl->sp_reg = sp_reg;
}

}

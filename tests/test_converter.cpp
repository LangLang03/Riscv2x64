#include <gtest/gtest.h>
#include "converter.h"
#include "riscv_decoder.h"
#include "x64_encoder.h"

class ConverterTest : public ::testing::Test {
protected:
    riscv_to_x64::Converter converter;
};

TEST_F(ConverterTest, ConvertEmptyInstruction) {
    std::vector<uint8_t> empty;
    auto result = converter.convert(empty);
    EXPECT_TRUE(result.empty());
    EXPECT_FALSE(converter.getLastError().empty());
}

TEST_F(ConverterTest, ConvertInvalidInstructionSize) {
    std::vector<uint8_t> small = {0x00, 0x01};
    auto result = converter.convert(small);
    EXPECT_TRUE(result.empty());
    EXPECT_EQ(converter.getLastError(), "Invalid instruction size");
}

class RiscvDecoderTest : public ::testing::Test {
protected:
    riscv_to_x64::RiscvDecoder decoder;
};

TEST_F(RiscvDecoderTest, DecodeRTypeInstruction) {
    uint32_t add_inst = 0x003100B3;
    auto decoded = decoder.decode(add_inst);
    EXPECT_EQ(decoded.opcode, 0x33);
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::R_TYPE);
    EXPECT_EQ(decoded.mnemonic, "ADD");
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, IsValidInstruction) {
    uint32_t valid_inst = 0x003100B3;
    EXPECT_TRUE(decoder.isValid(valid_inst));
    
    uint32_t invalid_inst = 0x00000000;
    EXPECT_FALSE(decoder.isValid(invalid_inst));
}

TEST_F(RiscvDecoderTest, DecodeRV64I_ADD) {
    uint32_t add_inst = 0x003100B3;
    auto decoded = decoder.decode(add_inst);
    EXPECT_EQ(decoded.mnemonic, "ADD");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64I);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_SUB) {
    uint32_t sub_inst = 0x403100B3;
    auto decoded = decoder.decode(sub_inst);
    EXPECT_EQ(decoded.mnemonic, "SUB");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64I);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_ADDI) {
    uint32_t addi_inst = 0x00108113;
    auto decoded = decoder.decode(addi_inst);
    EXPECT_EQ(decoded.mnemonic, "ADDI");
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::I_TYPE);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_LUI) {
    uint32_t lui_inst = 0x00002537;
    auto decoded = decoder.decode(lui_inst);
    EXPECT_EQ(decoded.mnemonic, "LUI");
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::U_TYPE);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_AUIPC) {
    uint32_t auipc_inst = 0x00002517;
    auto decoded = decoder.decode(auipc_inst);
    EXPECT_EQ(decoded.mnemonic, "AUIPC");
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::U_TYPE);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_JAL) {
    uint32_t jal_inst = 0x000000EF;
    auto decoded = decoder.decode(jal_inst);
    EXPECT_EQ(decoded.mnemonic, "JAL");
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::J_TYPE);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_JALR) {
    uint32_t jalr_inst = 0x000100E7;
    auto decoded = decoder.decode(jalr_inst);
    EXPECT_EQ(decoded.mnemonic, "JALR");
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::I_TYPE);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_BranchInstructions) {
    uint32_t beq_inst = 0x00008663;
    auto beq_decoded = decoder.decode(beq_inst);
    EXPECT_EQ(beq_decoded.mnemonic, "BEQ");
    EXPECT_TRUE(beq_decoded.valid);
    
    uint32_t bne_inst = 0x01009663;
    auto bne_decoded = decoder.decode(bne_inst);
    EXPECT_EQ(bne_decoded.mnemonic, "BNE");
    EXPECT_TRUE(bne_decoded.valid);
    
    uint32_t blt_inst = 0x0000C663;
    auto blt_decoded = decoder.decode(blt_inst);
    EXPECT_EQ(blt_decoded.mnemonic, "BLT");
    EXPECT_TRUE(blt_decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_LoadInstructions) {
    uint32_t lb_inst = 0x00008503;
    auto lb_decoded = decoder.decode(lb_inst);
    EXPECT_EQ(lb_decoded.mnemonic, "LB");
    EXPECT_TRUE(lb_decoded.valid);
    
    uint32_t lh_inst = 0x00009503;
    auto lh_decoded = decoder.decode(lh_inst);
    EXPECT_EQ(lh_decoded.mnemonic, "LH");
    EXPECT_TRUE(lh_decoded.valid);
    
    uint32_t lw_inst = 0x0000A503;
    auto lw_decoded = decoder.decode(lw_inst);
    EXPECT_EQ(lw_decoded.mnemonic, "LW");
    EXPECT_TRUE(lw_decoded.valid);
    
    uint32_t ld_inst = 0x0000B503;
    auto ld_decoded = decoder.decode(ld_inst);
    EXPECT_EQ(ld_decoded.mnemonic, "LD");
    EXPECT_TRUE(ld_decoded.is_64bit);
    EXPECT_TRUE(ld_decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_StoreInstructions) {
    uint32_t sb_inst = 0x00008023;
    auto sb_decoded = decoder.decode(sb_inst);
    EXPECT_EQ(sb_decoded.mnemonic, "SB");
    EXPECT_TRUE(sb_decoded.valid);
    
    uint32_t sh_inst = 0x00009023;
    auto sh_decoded = decoder.decode(sh_inst);
    EXPECT_EQ(sh_decoded.mnemonic, "SH");
    EXPECT_TRUE(sh_decoded.valid);
    
    uint32_t sw_inst = 0x0000A023;
    auto sw_decoded = decoder.decode(sw_inst);
    EXPECT_EQ(sw_decoded.mnemonic, "SW");
    EXPECT_TRUE(sw_decoded.valid);
    
    uint32_t sd_inst = 0x0000B023;
    auto sd_decoded = decoder.decode(sd_inst);
    EXPECT_EQ(sd_decoded.mnemonic, "SD");
    EXPECT_TRUE(sd_decoded.is_64bit);
    EXPECT_TRUE(sd_decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64I_64BitInstructions) {
    uint32_t addw_inst = 0x003100BB;
    auto addw_decoded = decoder.decode(addw_inst);
    EXPECT_EQ(addw_decoded.mnemonic, "ADDW");
    EXPECT_TRUE(addw_decoded.is_64bit);
    EXPECT_TRUE(addw_decoded.valid);
    
    uint32_t subw_inst = 0x403100BB;
    auto subw_decoded = decoder.decode(subw_inst);
    EXPECT_EQ(subw_decoded.mnemonic, "SUBW");
    EXPECT_TRUE(subw_decoded.is_64bit);
    EXPECT_TRUE(subw_decoded.valid);
    
    uint32_t addiw_inst = 0x0010811B;
    auto addiw_decoded = decoder.decode(addiw_inst);
    EXPECT_EQ(addiw_decoded.mnemonic, "ADDIW");
    EXPECT_TRUE(addiw_decoded.is_64bit);
    EXPECT_TRUE(addiw_decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64M_MUL) {
    uint32_t mul_inst = 0x023100B3;
    auto decoded = decoder.decode(mul_inst);
    EXPECT_EQ(decoded.mnemonic, "MUL");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64M);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64M_DIV) {
    uint32_t div_inst = 0x023140B3;
    auto decoded = decoder.decode(div_inst);
    EXPECT_EQ(decoded.mnemonic, "DIV");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64M);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64M_REM) {
    uint32_t rem_inst = 0x023160B3;
    auto decoded = decoder.decode(rem_inst);
    EXPECT_EQ(decoded.mnemonic, "REM");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64M);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64M_MULW) {
    uint32_t mulw_inst = 0x023100BB;
    auto decoded = decoder.decode(mulw_inst);
    EXPECT_EQ(decoded.mnemonic, "MULW");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64M);
    EXPECT_TRUE(decoded.is_64bit);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64A_LR_W) {
    uint32_t lr_w_inst = 0x1000A2AF;
    auto decoded = decoder.decode(lr_w_inst);
    EXPECT_EQ(decoded.mnemonic, "LR.W");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64A);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64A_SC_W) {
    uint32_t sc_w_inst = 0x1A30A2AF;
    auto decoded = decoder.decode(sc_w_inst);
    EXPECT_EQ(decoded.mnemonic, "SC.W");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64A);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64A_AMOSWAP_W) {
    uint32_t amoswap_w_inst = 0x0830A2AF;
    auto decoded = decoder.decode(amoswap_w_inst);
    EXPECT_EQ(decoded.mnemonic, "AMOSWAP.W");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64A);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64A_AMOADD_W) {
    uint32_t amoadd_w_inst = 0x0030A2AF;
    auto decoded = decoder.decode(amoadd_w_inst);
    EXPECT_EQ(decoded.mnemonic, "AMOADD.W");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64A);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64A_LR_D) {
    uint32_t lr_d_inst = 0x1000B2AF;
    auto decoded = decoder.decode(lr_d_inst);
    EXPECT_EQ(decoded.mnemonic, "LR.D");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64A);
    EXPECT_TRUE(decoded.is_64bit);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64F_FLW) {
    uint32_t flw_inst = 0x0000A507;
    auto decoded = decoder.decode(flw_inst);
    EXPECT_EQ(decoded.mnemonic, "FLW");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64F);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64F_FSW) {
    uint32_t fsw_inst = 0x0000A027;
    auto decoded = decoder.decode(fsw_inst);
    EXPECT_EQ(decoded.mnemonic, "FSW");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64F);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64F_FADD_S) {
    uint32_t fadd_s_inst = 0x0010F053;
    auto decoded = decoder.decode(fadd_s_inst);
    EXPECT_EQ(decoded.mnemonic, "FADD.S");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64F);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64F_FSUB_S) {
    uint32_t fsub_s_inst = 0x0810F053;
    auto decoded = decoder.decode(fsub_s_inst);
    EXPECT_EQ(decoded.mnemonic, "FSUB.S");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64F);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64F_FMUL_S) {
    uint32_t fmul_s_inst = 0x1010F053;
    auto decoded = decoder.decode(fmul_s_inst);
    EXPECT_EQ(decoded.mnemonic, "FMUL.S");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64F);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64D_FLD) {
    uint32_t fld_inst = 0x0000B507;
    auto decoded = decoder.decode(fld_inst);
    EXPECT_EQ(decoded.mnemonic, "FLD");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64D);
    EXPECT_TRUE(decoded.is_64bit);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64D_FSD) {
    uint32_t fsd_inst = 0x0000B027;
    auto decoded = decoder.decode(fsd_inst);
    EXPECT_EQ(decoded.mnemonic, "FSD");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64D);
    EXPECT_TRUE(decoded.is_64bit);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64D_FADD_D) {
    uint32_t fadd_d_inst = 0x0210F053;
    auto decoded = decoder.decode(fadd_d_inst);
    EXPECT_EQ(decoded.mnemonic, "FADD.D");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64D);
    EXPECT_TRUE(decoded.is_64bit);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeRV64D_FSUB_D) {
    uint32_t fsub_d_inst = 0x0A10F053;
    auto decoded = decoder.decode(fsub_d_inst);
    EXPECT_EQ(decoded.mnemonic, "FSUB.D");
    EXPECT_EQ(decoded.extension, riscv_to_x64::ExtensionType::RV64D);
    EXPECT_TRUE(decoded.is_64bit);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeImmediateSignExtension) {
    uint32_t addi_negative = 0xFFF08113;
    auto decoded = decoder.decode(addi_negative);
    EXPECT_EQ(decoded.mnemonic, "ADDI");
    EXPECT_EQ(decoded.imm, -1);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeBranchImmediate) {
    uint32_t beq_inst = 0xFE008AE3;
    auto decoded = decoder.decode(beq_inst);
    EXPECT_EQ(decoded.mnemonic, "BEQ");
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::B_TYPE);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeJALImmediate) {
    uint32_t jal_inst = 0x0FF000EF;
    auto decoded = decoder.decode(jal_inst);
    EXPECT_EQ(decoded.mnemonic, "JAL");
    EXPECT_EQ(decoded.type, riscv_to_x64::InstructionType::J_TYPE);
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeFENCE) {
    uint32_t fence_inst = 0x0FF0000F;
    auto decoded = decoder.decode(fence_inst);
    EXPECT_EQ(decoded.mnemonic, "FENCE");
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeSYSTEM) {
    uint32_t ecall_inst = 0x00000073;
    auto decoded = decoder.decode(ecall_inst);
    EXPECT_EQ(decoded.mnemonic, "ECALL");
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, Decode64BitMode) {
    uint32_t add_inst = 0x003100B3;
    auto decoded = decoder.decode64(add_inst);
    EXPECT_TRUE(decoded.is_64bit);
    EXPECT_EQ(decoded.mnemonic, "ADD");
    EXPECT_TRUE(decoded.valid);
}

TEST_F(RiscvDecoderTest, DecodeUnknownOpcode) {
    uint32_t unknown_inst = 0x000000FF;
    auto decoded = decoder.decode(unknown_inst);
    EXPECT_FALSE(decoded.valid);
}

class X64EncoderTest : public ::testing::Test {
protected:
    riscv_to_x64::X64Encoder encoder;
};

TEST_F(X64EncoderTest, EncodeReturnsEmptyForUnimplemented) {
    riscv_to_x64::RiscvInstruction inst;
    inst.opcode = 0x33;
    inst.mnemonic = "R-type";
    auto result = encoder.encode(inst);
    EXPECT_TRUE(result.empty());
}

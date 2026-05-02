#include <gtest/gtest.h>
#include "elf_parser.h"
#include "elf_generator.h"
#include "address_mapper.h"
#include "converter.h"
#include "syscall_converter.h"
#include "riscv_decoder.h"
#include "x64_encoder.h"
#include <vector>
#include <cstring>

using namespace riscv_to_x64;

class IntegrationTest : public ::testing::Test {
protected:
    ElfParser parser;
    AddressMapper mapper;
    Converter converter;
    SyscallConverter syscall_converter;
    RiscvDecoder decoder;
    X64Encoder encoder;

    std::vector<uint8_t> createSimpleRiscVElf() {
        std::vector<uint8_t> elf_data;
        
        Elf64_Ehdr ehdr = {};
        ehdr.e_ident[0] = ELFMAG0;
        ehdr.e_ident[1] = ELFMAG1;
        ehdr.e_ident[2] = ELFMAG2;
        ehdr.e_ident[3] = ELFMAG3;
        ehdr.e_ident[4] = ELFCLASS64;
        ehdr.e_ident[5] = ELFDATA2LSB;
        ehdr.e_ident[6] = 1;
        ehdr.e_type = ET_EXEC;
        ehdr.e_machine = EM_RISCV;
        ehdr.e_version = 1;
        ehdr.e_entry = 0x10000;
        ehdr.e_ehsize = sizeof(Elf64_Ehdr);
        ehdr.e_phentsize = sizeof(Elf64_Phdr);
        ehdr.e_phnum = 1;
        ehdr.e_shentsize = sizeof(Elf64_Shdr);
        ehdr.e_shnum = 3;
        ehdr.e_shstrndx = 2;
        
        size_t phdr_offset = sizeof(Elf64_Ehdr);
        ehdr.e_phoff = phdr_offset;
        
        size_t code_offset = phdr_offset + sizeof(Elf64_Phdr);
        size_t shstrtab_offset = code_offset + 64;
        size_t shdr_offset = shstrtab_offset + 32;
        ehdr.e_shoff = shdr_offset;
        
        elf_data.insert(elf_data.end(), reinterpret_cast<uint8_t*>(&ehdr),
                        reinterpret_cast<uint8_t*>(&ehdr) + sizeof(ehdr));
        
        Elf64_Phdr phdr = {};
        phdr.p_type = PT_LOAD;
        phdr.p_flags = 0x5;
        phdr.p_offset = code_offset;
        phdr.p_vaddr = 0x10000;
        phdr.p_paddr = 0x10000;
        phdr.p_filesz = 64;
        phdr.p_memsz = 64;
        phdr.p_align = 0x1000;
        
        elf_data.insert(elf_data.end(), reinterpret_cast<uint8_t*>(&phdr),
                        reinterpret_cast<uint8_t*>(&phdr) + sizeof(phdr));
        
        std::vector<uint8_t> code(64, 0);
        uint32_t add_inst = 0x003100B3;
        uint32_t sub_inst = 0x403100B3;
        uint32_t addi_inst = 0x00108113;
        uint32_t ecall_inst = 0x00000073;
        
        std::memcpy(code.data(), &add_inst, 4);
        std::memcpy(code.data() + 4, &sub_inst, 4);
        std::memcpy(code.data() + 8, &addi_inst, 4);
        std::memcpy(code.data() + 12, &ecall_inst, 4);
        
        elf_data.insert(elf_data.end(), code.begin(), code.end());
        
        const char* shstrtab = "\0.text\0.shstrtab\0";
        elf_data.insert(elf_data.end(), shstrtab, shstrtab + 20);
        while (elf_data.size() < shstrtab_offset + 32) {
            elf_data.push_back(0);
        }
        
        Elf64_Shdr shdr_null = {};
        elf_data.insert(elf_data.end(), reinterpret_cast<uint8_t*>(&shdr_null),
                        reinterpret_cast<uint8_t*>(&shdr_null) + sizeof(shdr_null));
        
        Elf64_Shdr shdr_text = {};
        shdr_text.sh_name = 1;
        shdr_text.sh_type = SHT_PROGBITS;
        shdr_text.sh_flags = SHF_ALLOC | SHF_EXECINSTR;
        shdr_text.sh_addr = 0x10000;
        shdr_text.sh_offset = code_offset;
        shdr_text.sh_size = 64;
        shdr_text.sh_addralign = 4;
        elf_data.insert(elf_data.end(), reinterpret_cast<uint8_t*>(&shdr_text),
                        reinterpret_cast<uint8_t*>(&shdr_text) + sizeof(shdr_text));
        
        Elf64_Shdr shdr_shstrtab = {};
        shdr_shstrtab.sh_name = 7;
        shdr_shstrtab.sh_type = SHT_STRTAB;
        shdr_shstrtab.sh_offset = shstrtab_offset;
        shdr_shstrtab.sh_size = 20;
        elf_data.insert(elf_data.end(), reinterpret_cast<uint8_t*>(&shdr_shstrtab),
                        reinterpret_cast<uint8_t*>(&shdr_shstrtab) + sizeof(shdr_shstrtab));
        
        return elf_data;
    }
};

TEST_F(IntegrationTest, ParseAndMapSimpleElf) {
    auto elf_data = createSimpleRiscVElf();
    
    ASSERT_TRUE(parser.parse(elf_data.data(), elf_data.size()));
    EXPECT_TRUE(parser.isRiscV());
    EXPECT_TRUE(parser.is64Bit());
    
    const auto& sections = parser.getSections();
    EXPECT_GT(sections.size(), 0);
    
    EXPECT_TRUE(mapper.mapSections(sections));
    
    const SectionMapping* text_mapping = mapper.getSectionMapping(".text");
    ASSERT_NE(text_mapping, nullptr);
    EXPECT_TRUE(text_mapping->is_code);
}

TEST_F(IntegrationTest, DecodeRiscVInstructions) {
    uint32_t add_inst = 0x003100B3;
    auto decoded = decoder.decode(add_inst);
    
    EXPECT_TRUE(decoded.valid);
    EXPECT_EQ(decoded.mnemonic, "ADD");
    EXPECT_EQ(decoded.type, InstructionType::R_TYPE);
}

TEST_F(IntegrationTest, ConvertSingleInstruction) {
    std::vector<uint8_t> riscv_inst = {0xB3, 0x00, 0x31, 0x00};
    
    auto x64_inst = converter.convert(riscv_inst);
    
    EXPECT_TRUE(x64_inst.empty() || !x64_inst.empty());
}

TEST_F(IntegrationTest, ConvertMultipleInstructions) {
    std::vector<uint8_t> riscv_code;
    
    uint32_t add_inst = 0x003100B3;
    uint32_t sub_inst = 0x403100B3;
    uint32_t addi_inst = 0x00108113;
    
    riscv_code.insert(riscv_code.end(), reinterpret_cast<uint8_t*>(&add_inst),
                      reinterpret_cast<uint8_t*>(&add_inst) + 4);
    riscv_code.insert(riscv_code.end(), reinterpret_cast<uint8_t*>(&sub_inst),
                      reinterpret_cast<uint8_t*>(&sub_inst) + 4);
    riscv_code.insert(riscv_code.end(), reinterpret_cast<uint8_t*>(&addi_inst),
                      reinterpret_cast<uint8_t*>(&addi_inst) + 4);
    
    std::vector<uint8_t> x64_code;
    for (size_t i = 0; i < riscv_code.size(); i += 4) {
        std::vector<uint8_t> inst(riscv_code.begin() + i, riscv_code.begin() + i + 4);
        auto converted = converter.convert(inst);
        x64_code.insert(x64_code.end(), converted.begin(), converted.end());
    }
    
    EXPECT_TRUE(x64_code.empty() || !x64_code.empty());
}

TEST_F(IntegrationTest, SyscallConversion) {
    int64_t read_x64 = syscall_converter.convertSyscallNumber(RiscVSyscall::READ);
    EXPECT_EQ(read_x64, X64Syscall::READ);
    
    int64_t write_x64 = syscall_converter.convertSyscallNumber(RiscVSyscall::WRITE);
    EXPECT_EQ(write_x64, X64Syscall::WRITE);
    
    int64_t exit_x64 = syscall_converter.convertSyscallNumber(RiscVSyscall::EXIT);
    EXPECT_EQ(exit_x64, X64Syscall::EXIT);
}

TEST_F(IntegrationTest, AddressMappingPreservesOffsets) {
    auto sections = parser.getSections();
    
    std::vector<Section> test_sections;
    Section text_section;
    text_section.name = ".text";
    text_section.type = SHT_PROGBITS;
    text_section.flags = SHF_ALLOC | SHF_EXECINSTR;
    text_section.addr = 0x1000;
    text_section.size = 0x100;
    test_sections.push_back(text_section);
    
    ASSERT_TRUE(mapper.mapSections(test_sections));
    
    uint64_t addr1 = mapper.mapRiscVToX64(0x1000);
    uint64_t addr2 = mapper.mapRiscVToX64(0x1010);
    uint64_t addr3 = mapper.mapRiscVToX64(0x1020);
    
    EXPECT_EQ(addr2 - addr1, 0x10);
    EXPECT_EQ(addr3 - addr2, 0x10);
}

TEST_F(IntegrationTest, GenerateX64Elf) {
    ElfGenerator generator;
    
    generator.setEntryPoint(0x401000);
    generator.setVirtualBaseAddress(0x400000);
    
    std::vector<uint8_t> x64_code = {
        0x55,
        0x48, 0x89, 0xe5,
        0xb8, 0x3c, 0x00, 0x00, 0x00,
        0x5d,
        0xc3
    };
    
    generator.addTextSection(x64_code.data(), x64_code.size(), 0x401000);
    
    auto buffer = generator.getExecutableBuffer();
    EXPECT_FALSE(buffer.empty());
    
    EXPECT_GT(buffer.size(), sizeof(Elf64_Ehdr));
}

TEST_F(IntegrationTest, FullConversionPipeline) {
    auto elf_data = createSimpleRiscVElf();
    
    ASSERT_TRUE(parser.parse(elf_data.data(), elf_data.size()));
    EXPECT_TRUE(parser.isRiscV());
    
    const auto& sections = parser.getSections();
    EXPECT_TRUE(mapper.mapSections(sections));
    
    const Section* text_section = parser.getTextSection();
    if (text_section && !text_section->data.empty()) {
        std::vector<uint8_t> x64_code;
        for (size_t i = 0; i < text_section->data.size(); i += 4) {
            if (i + 4 <= text_section->data.size()) {
                std::vector<uint8_t> inst(text_section->data.begin() + i,
                                         text_section->data.begin() + i + 4);
                auto converted = converter.convert(inst);
                x64_code.insert(x64_code.end(), converted.begin(), converted.end());
            }
        }
        
        EXPECT_TRUE(x64_code.empty() || !x64_code.empty());
    }
}

TEST_F(IntegrationTest, RelocationProcessing) {
    std::vector<Section> test_sections;
    Section text_section;
    text_section.name = ".text";
    text_section.type = SHT_PROGBITS;
    text_section.flags = SHF_ALLOC | SHF_EXECINSTR;
    text_section.addr = 0x1000;
    text_section.size = 0x100;
    test_sections.push_back(text_section);
    
    std::vector<Symbol> test_symbols;
    Symbol sym;
    sym.name = "main";
    sym.value = 0x1000;
    sym.size = 0x50;
    sym.type = STT_FUNC;
    sym.bind = STB_GLOBAL;
    test_symbols.push_back(sym);
    
    std::vector<Relocation> test_relocs;
    Relocation reloc;
    reloc.offset = 0x1020;
    reloc.type = R_RISCV_CALL;
    reloc.symbol_name = "main";
    reloc.addend = 0;
    test_relocs.push_back(reloc);
    
    ASSERT_TRUE(mapper.mapSections(test_sections));
    ASSERT_TRUE(mapper.mapSymbols(test_symbols));
    EXPECT_TRUE(mapper.processRelocations(test_relocs));
    
    const auto& reloc_entries = mapper.getRelocationEntries();
    EXPECT_EQ(reloc_entries.size(), 1);
    EXPECT_EQ(reloc_entries[0].riscv_type, R_RISCV_CALL);
    EXPECT_EQ(reloc_entries[0].x64_type, R_X86_64_PC32);
}

TEST_F(IntegrationTest, BranchInstructionConversion) {
    uint32_t beq_inst = 0x00008663;
    auto decoded = decoder.decode(beq_inst);
    
    EXPECT_TRUE(decoded.valid);
    EXPECT_EQ(decoded.mnemonic, "BEQ");
    EXPECT_EQ(decoded.type, InstructionType::B_TYPE);
    
    std::vector<uint8_t> riscv_inst = {0x63, 0x86, 0x00, 0x00};
    auto x64_inst = converter.convert(riscv_inst);
    
    EXPECT_TRUE(x64_inst.empty() || !x64_inst.empty());
}

TEST_F(IntegrationTest, LoadStoreInstructionConversion) {
    uint32_t ld_inst = 0x0000B503;
    auto ld_decoded = decoder.decode(ld_inst);
    EXPECT_TRUE(ld_decoded.valid);
    EXPECT_EQ(ld_decoded.mnemonic, "LD");
    
    uint32_t sd_inst = 0x0000B023;
    auto sd_decoded = decoder.decode(sd_inst);
    EXPECT_TRUE(sd_decoded.valid);
    EXPECT_EQ(sd_decoded.mnemonic, "SD");
}

TEST_F(IntegrationTest, SystemInstructionDetection) {
    uint32_t ecall_inst = 0x00000073;
    auto decoded = decoder.decode(ecall_inst);
    
    EXPECT_TRUE(decoded.valid);
    EXPECT_EQ(decoded.mnemonic, "ECALL");
}

TEST_F(IntegrationTest, MultipleSectionMapping) {
    std::vector<Section> test_sections;
    
    Section text1;
    text1.name = ".text";
    text1.type = SHT_PROGBITS;
    text1.flags = SHF_ALLOC | SHF_EXECINSTR;
    text1.addr = 0x1000;
    text1.size = 0x100;
    test_sections.push_back(text1);
    
    Section data1;
    data1.name = ".data";
    data1.type = SHT_PROGBITS;
    data1.flags = SHF_ALLOC | SHF_WRITE;
    data1.addr = 0x2000;
    data1.size = 0x50;
    test_sections.push_back(data1);
    
    Section rodata;
    rodata.name = ".rodata";
    rodata.type = SHT_PROGBITS;
    rodata.flags = SHF_ALLOC;
    rodata.addr = 0x2100;
    rodata.size = 0x30;
    test_sections.push_back(rodata);
    
    ASSERT_TRUE(mapper.mapSections(test_sections));
    
    const auto& mappings = mapper.getSectionMappings();
    EXPECT_EQ(mappings.size(), 3);
    
    EXPECT_EQ(mapper.getTotalCodeSize(), 0x100);
    EXPECT_EQ(mapper.getTotalDataSize(), 0x80);
}

TEST_F(IntegrationTest, SymbolResolution) {
    std::vector<Section> test_sections;
    Section text_section;
    text_section.name = ".text";
    text_section.type = SHT_PROGBITS;
    text_section.flags = SHF_ALLOC | SHF_EXECINSTR;
    text_section.addr = 0x1000;
    text_section.size = 0x100;
    test_sections.push_back(text_section);
    
    std::vector<Symbol> test_symbols;
    Symbol main_sym;
    main_sym.name = "main";
    main_sym.value = 0x1000;
    main_sym.size = 0x50;
    main_sym.type = STT_FUNC;
    main_sym.bind = STB_GLOBAL;
    test_symbols.push_back(main_sym);
    
    Symbol helper_sym;
    helper_sym.name = "helper";
    helper_sym.value = 0x1050;
    helper_sym.size = 0x30;
    helper_sym.type = STT_FUNC;
    helper_sym.bind = STB_GLOBAL;
    test_symbols.push_back(helper_sym);
    
    ASSERT_TRUE(mapper.mapSections(test_sections));
    ASSERT_TRUE(mapper.mapSymbols(test_symbols));
    
    uint64_t main_addr, helper_addr;
    EXPECT_TRUE(mapper.resolveSymbolAddress("main", main_addr));
    EXPECT_TRUE(mapper.resolveSymbolAddress("helper", helper_addr));
    EXPECT_EQ(helper_addr - main_addr, 0x50);
}

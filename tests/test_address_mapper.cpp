#include <gtest/gtest.h>
#include "address_mapper.h"
#include "elf_parser.h"
#include <vector>

using namespace riscv_to_x64;

class AddressMapperTest : public ::testing::Test {
protected:
    AddressMapper mapper;

    std::vector<Section> createTestSections() {
        std::vector<Section> sections;
        
        Section text_section;
        text_section.name = ".text";
        text_section.type = SHT_PROGBITS;
        text_section.flags = SHF_ALLOC | SHF_EXECINSTR;
        text_section.addr = 0x1000;
        text_section.offset = 0x1000;
        text_section.size = 0x100;
        text_section.index = 1;
        sections.push_back(text_section);
        
        Section data_section;
        data_section.name = ".data";
        data_section.type = SHT_PROGBITS;
        data_section.flags = SHF_ALLOC | SHF_WRITE;
        data_section.addr = 0x2000;
        data_section.offset = 0x2000;
        data_section.size = 0x50;
        data_section.index = 2;
        sections.push_back(data_section);
        
        Section rodata_section;
        rodata_section.name = ".rodata";
        rodata_section.type = SHT_PROGBITS;
        rodata_section.flags = SHF_ALLOC;
        rodata_section.addr = 0x2100;
        rodata_section.offset = 0x2100;
        rodata_section.size = 0x30;
        rodata_section.index = 3;
        sections.push_back(rodata_section);
        
        return sections;
    }

    std::vector<Symbol> createTestSymbols() {
        std::vector<Symbol> symbols;
        
        Symbol main_sym;
        main_sym.name = "main";
        main_sym.value = 0x1000;
        main_sym.size = 0x50;
        main_sym.type = STT_FUNC;
        main_sym.bind = STB_GLOBAL;
        main_sym.shndx = 1;
        symbols.push_back(main_sym);
        
        Symbol func_sym;
        func_sym.name = "helper_func";
        func_sym.value = 0x1050;
        func_sym.size = 0x30;
        func_sym.type = STT_FUNC;
        func_sym.bind = STB_GLOBAL;
        func_sym.shndx = 1;
        symbols.push_back(func_sym);
        
        Symbol data_sym;
        data_sym.name = "global_var";
        data_sym.value = 0x2000;
        data_sym.size = 0x10;
        data_sym.type = STT_OBJECT;
        data_sym.bind = STB_GLOBAL;
        data_sym.shndx = 2;
        symbols.push_back(data_sym);
        
        return symbols;
    }

    std::vector<Relocation> createTestRelocations() {
        std::vector<Relocation> relocs;
        
        Relocation reloc1;
        reloc1.offset = 0x1020;
        reloc1.type = R_RISCV_CALL;
        reloc1.symbol_index = 2;
        reloc1.symbol_name = "global_var";
        reloc1.addend = 0;
        relocs.push_back(reloc1);
        
        Relocation reloc2;
        reloc2.offset = 0x1040;
        reloc2.type = R_RISCV_BRANCH;
        reloc2.symbol_index = 1;
        reloc2.symbol_name = "main";
        reloc2.addend = 0;
        relocs.push_back(reloc2);
        
        return relocs;
    }
};

TEST_F(AddressMapperTest, DefaultConfig) {
    auto config = mapper.getConfig();
    EXPECT_EQ(config.code_base_addr, 0x400000);
    EXPECT_EQ(config.data_base_addr, 0x600000);
    EXPECT_EQ(config.page_size, 0x1000);
    EXPECT_TRUE(config.preserve_relative_offsets);
    EXPECT_TRUE(config.align_sections);
}

TEST_F(AddressMapperTest, SetConfig) {
    MappingConfig config;
    config.code_base_addr = 0x800000;
    config.data_base_addr = 0xA00000;
    config.page_size = 0x2000;
    config.preserve_relative_offsets = false;
    config.align_sections = false;
    
    mapper.setConfig(config);
    
    auto retrieved = mapper.getConfig();
    EXPECT_EQ(retrieved.code_base_addr, 0x800000);
    EXPECT_EQ(retrieved.data_base_addr, 0xA00000);
    EXPECT_EQ(retrieved.page_size, 0x2000);
    EXPECT_FALSE(retrieved.preserve_relative_offsets);
    EXPECT_FALSE(retrieved.align_sections);
}

TEST_F(AddressMapperTest, MapSections) {
    auto sections = createTestSections();
    
    EXPECT_TRUE(mapper.mapSections(sections));
    
    const auto& mappings = mapper.getSectionMappings();
    EXPECT_EQ(mappings.size(), 3);
}

TEST_F(AddressMapperTest, MapCodeSection) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    const SectionMapping* text_mapping = mapper.getSectionMapping(".text");
    ASSERT_NE(text_mapping, nullptr);
    EXPECT_TRUE(text_mapping->is_code);
    EXPECT_FALSE(text_mapping->is_data);
    EXPECT_EQ(text_mapping->riscv_addr, 0x1000);
    EXPECT_EQ(text_mapping->size, 0x100);
}

TEST_F(AddressMapperTest, MapDataSection) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    const SectionMapping* data_mapping = mapper.getSectionMapping(".data");
    ASSERT_NE(data_mapping, nullptr);
    EXPECT_FALSE(data_mapping->is_code);
    EXPECT_TRUE(data_mapping->is_data);
    EXPECT_EQ(data_mapping->riscv_addr, 0x2000);
    EXPECT_EQ(data_mapping->size, 0x50);
}

TEST_F(AddressMapperTest, MapSymbols) {
    auto sections = createTestSections();
    auto symbols = createTestSymbols();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    EXPECT_TRUE(mapper.mapSymbols(symbols));
    
    const auto& sym_mappings = mapper.getSymbolMappings();
    EXPECT_EQ(sym_mappings.size(), 3);
}

TEST_F(AddressMapperTest, ResolveSymbol) {
    auto sections = createTestSections();
    auto symbols = createTestSymbols();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    ASSERT_TRUE(mapper.mapSymbols(symbols));
    
    uint64_t x64_addr;
    EXPECT_TRUE(mapper.resolveSymbolAddress("main", x64_addr));
    EXPECT_NE(x64_addr, 0);
    
    EXPECT_TRUE(mapper.resolveSymbolAddress("global_var", x64_addr));
    EXPECT_NE(x64_addr, 0);
}

TEST_F(AddressMapperTest, ResolveNonexistentSymbol) {
    auto sections = createTestSections();
    auto symbols = createTestSymbols();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    ASSERT_TRUE(mapper.mapSymbols(symbols));
    
    uint64_t x64_addr;
    EXPECT_FALSE(mapper.resolveSymbolAddress("nonexistent", x64_addr));
}

TEST_F(AddressMapperTest, ProcessRelocations) {
    auto sections = createTestSections();
    auto symbols = createTestSymbols();
    auto relocs = createTestRelocations();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    ASSERT_TRUE(mapper.mapSymbols(symbols));
    EXPECT_TRUE(mapper.processRelocations(relocs));
    
    const auto& reloc_entries = mapper.getRelocationEntries();
    EXPECT_EQ(reloc_entries.size(), 2);
}

TEST_F(AddressMapperTest, MapRiscVToX64Address) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t riscv_addr = 0x1000;
    uint64_t x64_addr = mapper.mapRiscVToX64(riscv_addr);
    EXPECT_NE(x64_addr, 0);
    
    uint64_t riscv_addr2 = 0x1050;
    uint64_t x64_addr2 = mapper.mapRiscVToX64(riscv_addr2);
    EXPECT_EQ(x64_addr2 - x64_addr, 0x50);
}

TEST_F(AddressMapperTest, MapX64ToRiscVAddress) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t riscv_addr = 0x1000;
    uint64_t x64_addr = mapper.mapRiscVToX64(riscv_addr);
    
    uint64_t mapped_back = mapper.mapX64ToRiscV(x64_addr);
    EXPECT_EQ(mapped_back, riscv_addr);
}

TEST_F(AddressMapperTest, MapCodeAddress) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t x64_addr = mapper.mapCodeAddress(0x1020);
    EXPECT_NE(x64_addr, 0);
}

TEST_F(AddressMapperTest, MapDataAddress) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t x64_addr = mapper.mapDataAddress(0x2010);
    EXPECT_NE(x64_addr, 0);
}

TEST_F(AddressMapperTest, GetCodeBaseAddress) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t base = mapper.getCodeBaseAddress();
    EXPECT_EQ(base, 0x400000);
}

TEST_F(AddressMapperTest, GetDataBaseAddress) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t base = mapper.getDataBaseAddress();
    EXPECT_EQ(base, 0x600000);
}

TEST_F(AddressMapperTest, GetTotalCodeSize) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t size = mapper.getTotalCodeSize();
    EXPECT_EQ(size, 0x100);
}

TEST_F(AddressMapperTest, GetTotalDataSize) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t size = mapper.getTotalDataSize();
    EXPECT_EQ(size, 0x80);
}

TEST_F(AddressMapperTest, ConvertRelocationType) {
    EXPECT_EQ(mapper.convertRelocationType(R_RISCV_32), R_X86_64_32);
    EXPECT_EQ(mapper.convertRelocationType(R_RISCV_64), R_X86_64_64);
    EXPECT_EQ(mapper.convertRelocationType(R_RISCV_BRANCH), R_X86_64_PC32);
    EXPECT_EQ(mapper.convertRelocationType(R_RISCV_JAL), R_X86_64_PC32);
    EXPECT_EQ(mapper.convertRelocationType(R_RISCV_CALL), R_X86_64_PC32);
}

TEST_F(AddressMapperTest, Clear) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    EXPECT_FALSE(mapper.getSectionMappings().empty());
    
    mapper.clear();
    EXPECT_TRUE(mapper.getSectionMappings().empty());
    EXPECT_TRUE(mapper.getSymbolMappings().empty());
    EXPECT_TRUE(mapper.getRelocationEntries().empty());
}

TEST_F(AddressMapperTest, GetNonexistentSectionMapping) {
    const SectionMapping* mapping = mapper.getSectionMapping(".nonexistent");
    EXPECT_EQ(mapping, nullptr);
}

TEST_F(AddressMapperTest, GetNonexistentSymbolMapping) {
    const SymbolMapping* mapping = mapper.getSymbolMapping("nonexistent");
    EXPECT_EQ(mapping, nullptr);
}

TEST_F(AddressMapperTest, GetRelocationEntryInvalidIndex) {
    const RelocationEntry* entry = mapper.getRelocationEntry(0);
    EXPECT_EQ(entry, nullptr);
}

TEST_F(AddressMapperTest, MapUnmappedAddress) {
    uint64_t x64_addr = mapper.mapRiscVToX64(0xDEADBEEF);
    EXPECT_EQ(x64_addr, 0);
}

TEST_F(AddressMapperTest, AlignmentTest) {
    MappingConfig config;
    config.code_base_addr = 0x400000;
    config.align_sections = true;
    config.code_alignment = 0x1000;
    mapper.setConfig(config);
    
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    const SectionMapping* text_mapping = mapper.getSectionMapping(".text");
    ASSERT_NE(text_mapping, nullptr);
    EXPECT_EQ(text_mapping->x64_addr, 0x400000);
}

TEST_F(AddressMapperTest, NoAlignmentTest) {
    MappingConfig config;
    config.code_base_addr = 0x400000;
    config.data_base_addr = 0x600000;
    config.align_sections = false;
    mapper.setConfig(config);
    
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    const SectionMapping* text_mapping = mapper.getSectionMapping(".text");
    ASSERT_NE(text_mapping, nullptr);
    EXPECT_EQ(text_mapping->x64_addr, 0x400000);
}

TEST_F(AddressMapperTest, PreserveRelativeOffsets) {
    auto sections = createTestSections();
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    uint64_t offset1 = 0x10;
    uint64_t offset2 = 0x20;
    
    uint64_t addr1 = mapper.mapRiscVToX64(0x1000 + offset1);
    uint64_t addr2 = mapper.mapRiscVToX64(0x1000 + offset2);
    
    EXPECT_EQ(addr2 - addr1, offset2 - offset1);
}

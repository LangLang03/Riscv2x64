#include <gtest/gtest.h>
#include "elf_parser.h"
#include <vector>
#include <cstring>

using namespace riscv_to_x64;

class ElfParserTest : public ::testing::Test {
protected:
    ElfParser parser;

    std::vector<uint8_t> createMinimalElf64(bool is_riscv = true) {
        std::vector<uint8_t> data(sizeof(Elf64_Ehdr), 0);
        Elf64_Ehdr* hdr = reinterpret_cast<Elf64_Ehdr*>(data.data());
        
        hdr->e_ident[0] = ELFMAG0;
        hdr->e_ident[1] = ELFMAG1;
        hdr->e_ident[2] = ELFMAG2;
        hdr->e_ident[3] = ELFMAG3;
        hdr->e_ident[4] = ELFCLASS64;
        hdr->e_ident[5] = ELFDATA2LSB;
        hdr->e_ident[6] = 1;
        hdr->e_ident[7] = 0;
        
        hdr->e_type = ET_EXEC;
        hdr->e_machine = is_riscv ? EM_RISCV : EM_X86_64;
        hdr->e_version = 1;
        hdr->e_entry = 0x1000;
        hdr->e_phoff = 0;
        hdr->e_shoff = 0;
        hdr->e_flags = 0;
        hdr->e_ehsize = sizeof(Elf64_Ehdr);
        hdr->e_phentsize = 0;
        hdr->e_phnum = 0;
        hdr->e_shentsize = 0;
        hdr->e_shnum = 0;
        hdr->e_shstrndx = 0;
        
        return data;
    }

    std::vector<uint8_t> createMinimalElf32() {
        std::vector<uint8_t> data(sizeof(Elf64_Ehdr), 0);
        Elf32_Ehdr* hdr = reinterpret_cast<Elf32_Ehdr*>(data.data());
        
        hdr->e_ident[0] = ELFMAG0;
        hdr->e_ident[1] = ELFMAG1;
        hdr->e_ident[2] = ELFMAG2;
        hdr->e_ident[3] = ELFMAG3;
        hdr->e_ident[4] = ELFCLASS32;
        hdr->e_ident[5] = ELFDATA2LSB;
        hdr->e_ident[6] = 1;
        hdr->e_ident[7] = 0;
        
        hdr->e_type = ET_EXEC;
        hdr->e_machine = EM_RISCV;
        hdr->e_version = 1;
        hdr->e_entry = 0x1000;
        hdr->e_phoff = 0;
        hdr->e_shoff = 0;
        hdr->e_flags = 0;
        hdr->e_ehsize = sizeof(Elf32_Ehdr);
        hdr->e_phentsize = 0;
        hdr->e_phnum = 0;
        hdr->e_shentsize = 0;
        hdr->e_shnum = 0;
        hdr->e_shstrndx = 0;
        
        return data;
    }

    std::vector<uint8_t> createElfWithSection() {
        std::vector<uint8_t> data;
        
        Elf64_Ehdr hdr = {};
        hdr.e_ident[0] = ELFMAG0;
        hdr.e_ident[1] = ELFMAG1;
        hdr.e_ident[2] = ELFMAG2;
        hdr.e_ident[3] = ELFMAG3;
        hdr.e_ident[4] = ELFCLASS64;
        hdr.e_ident[5] = ELFDATA2LSB;
        hdr.e_ident[6] = 1;
        hdr.e_type = ET_EXEC;
        hdr.e_machine = EM_RISCV;
        hdr.e_version = 1;
        hdr.e_entry = 0x1000;
        hdr.e_ehsize = sizeof(Elf64_Ehdr);
        hdr.e_phentsize = sizeof(Elf64_Phdr);
        hdr.e_phnum = 0;
        hdr.e_shentsize = sizeof(Elf64_Shdr);
        hdr.e_shnum = 2;
        hdr.e_shstrndx = 1;
        
        size_t shstrtab_offset = sizeof(Elf64_Ehdr);
        hdr.e_shoff = shstrtab_offset + 16;
        
        data.insert(data.end(), reinterpret_cast<uint8_t*>(&hdr), 
                    reinterpret_cast<uint8_t*>(&hdr) + sizeof(hdr));
        
        const char* shstrtab = "\0.text\0.shstrtab";
        data.insert(data.end(), shstrtab, shstrtab + 16);
        
        Elf64_Shdr shdr0 = {};
        shdr0.sh_name = 0;
        shdr0.sh_type = SHT_NULL;
        data.insert(data.end(), reinterpret_cast<uint8_t*>(&shdr0),
                    reinterpret_cast<uint8_t*>(&shdr0) + sizeof(shdr0));
        
        Elf64_Shdr shdr1 = {};
        shdr1.sh_name = 1;
        shdr1.sh_type = SHT_STRTAB;
        shdr1.sh_offset = shstrtab_offset;
        shdr1.sh_size = 16;
        data.insert(data.end(), reinterpret_cast<uint8_t*>(&shdr1),
                    reinterpret_cast<uint8_t*>(&shdr1) + sizeof(shdr1));
        
        return data;
    }
};

TEST_F(ElfParserTest, ParseInvalidData) {
    std::vector<uint8_t> empty;
    EXPECT_FALSE(parser.parse(empty.data(), empty.size()));
    EXPECT_FALSE(parser.getElfInfo().is_valid);
}

TEST_F(ElfParserTest, ParseTooSmallData) {
    std::vector<uint8_t> small = {0x7f, 'E', 'L', 'F'};
    EXPECT_FALSE(parser.parse(small.data(), small.size()));
    EXPECT_FALSE(parser.getElfInfo().is_valid);
}

TEST_F(ElfParserTest, ParseInvalidMagic) {
    std::vector<uint8_t> invalid_magic(sizeof(Elf64_Ehdr), 0);
    EXPECT_FALSE(parser.parse(invalid_magic.data(), invalid_magic.size()));
    EXPECT_FALSE(parser.getElfInfo().is_valid);
}

TEST_F(ElfParserTest, ParseValidElf64Header) {
    auto data = createMinimalElf64();
    EXPECT_TRUE(parser.parse(data.data(), data.size()));
    EXPECT_TRUE(parser.getElfInfo().is_valid);
}

TEST_F(ElfParserTest, ParseValidElf32Header) {
    auto data = createMinimalElf32();
    EXPECT_TRUE(parser.parse(data.data(), data.size()));
    EXPECT_TRUE(parser.getElfInfo().is_valid);
}

TEST_F(ElfParserTest, DetectRiscV) {
    auto data = createMinimalElf64(true);
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    EXPECT_TRUE(parser.isRiscV());
    EXPECT_FALSE(parser.isX86_64());
}

TEST_F(ElfParserTest, DetectX86_64) {
    auto data = createMinimalElf64(false);
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    EXPECT_FALSE(parser.isRiscV());
    EXPECT_TRUE(parser.isX86_64());
}

TEST_F(ElfParserTest, Detect64Bit) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    EXPECT_TRUE(parser.is64Bit());
    EXPECT_FALSE(parser.is32Bit());
}

TEST_F(ElfParserTest, Detect32Bit) {
    auto data = createMinimalElf32();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    EXPECT_TRUE(parser.is32Bit());
    EXPECT_FALSE(parser.is64Bit());
}

TEST_F(ElfParserTest, GetElfInfo) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const auto& info = parser.getElfInfo();
    EXPECT_EQ(info.type, ET_EXEC);
    EXPECT_EQ(info.machine, EM_RISCV);
    EXPECT_EQ(info.entry, 0x1000);
    EXPECT_TRUE(info.is_valid);
}

TEST_F(ElfParserTest, ParseSections) {
    auto data = createElfWithSection();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const auto& sections = parser.getSections();
    EXPECT_EQ(sections.size(), 2);
    EXPECT_EQ(sections[0].type, SHT_NULL);
    EXPECT_EQ(sections[1].type, SHT_STRTAB);
}

TEST_F(ElfParserTest, GetSectionByName) {
    auto data = createElfWithSection();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const auto& sections = parser.getSections();
    ASSERT_GE(sections.size(), 2);
    
    bool found_strtab = false;
    for (const auto& section : sections) {
        if (section.type == SHT_STRTAB) {
            found_strtab = true;
            break;
        }
    }
    EXPECT_TRUE(found_strtab);
}

TEST_F(ElfParserTest, GetNonExistentSection) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const Section* section = parser.getSection(".nonexistent");
    EXPECT_EQ(section, nullptr);
}

TEST_F(ElfParserTest, GetTextSection) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const Section* section = parser.getTextSection();
    EXPECT_EQ(section, nullptr);
}

TEST_F(ElfParserTest, GetLastError) {
    std::vector<uint8_t> invalid;
    parser.parse(invalid.data(), invalid.size());
    EXPECT_FALSE(parser.getLastError().empty());
}

TEST_F(ElfParserTest, ParseNonExistentFile) {
    EXPECT_FALSE(parser.parse("/nonexistent/path/to/file.elf"));
    EXPECT_FALSE(parser.getElfInfo().is_valid);
    EXPECT_FALSE(parser.getLastError().empty());
}

TEST_F(ElfParserTest, EmptySections) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const auto& sections = parser.getSections();
    EXPECT_TRUE(sections.empty());
}

TEST_F(ElfParserTest, EmptySegments) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const auto& segments = parser.getSegments();
    EXPECT_TRUE(segments.empty());
}

TEST_F(ElfParserTest, EmptySymbols) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const auto& symbols = parser.getSymbols();
    EXPECT_TRUE(symbols.empty());
}

TEST_F(ElfParserTest, EmptyRelocations) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    const auto& relocations = parser.getRelocations();
    EXPECT_TRUE(relocations.empty());
}

TEST_F(ElfParserTest, BigEndianElf) {
    std::vector<uint8_t> data(sizeof(Elf64_Ehdr), 0);
    Elf64_Ehdr* hdr = reinterpret_cast<Elf64_Ehdr*>(data.data());
    
    hdr->e_ident[0] = ELFMAG0;
    hdr->e_ident[1] = ELFMAG1;
    hdr->e_ident[2] = ELFMAG2;
    hdr->e_ident[3] = ELFMAG3;
    hdr->e_ident[4] = ELFCLASS64;
    hdr->e_ident[5] = ELFDATA2MSB;
    hdr->e_ident[6] = 1;
    
    hdr->e_type = ET_EXEC;
    hdr->e_machine = EM_RISCV;
    hdr->e_version = 1;
    
    EXPECT_TRUE(parser.parse(data.data(), data.size()));
    EXPECT_TRUE(parser.getElfInfo().is_valid);
}

TEST_F(ElfParserTest, InvalidElfClass) {
    std::vector<uint8_t> data(sizeof(Elf64_Ehdr), 0);
    Elf64_Ehdr* hdr = reinterpret_cast<Elf64_Ehdr*>(data.data());
    
    hdr->e_ident[0] = ELFMAG0;
    hdr->e_ident[1] = ELFMAG1;
    hdr->e_ident[2] = ELFMAG2;
    hdr->e_ident[3] = ELFMAG3;
    hdr->e_ident[4] = 0;
    hdr->e_ident[5] = ELFDATA2LSB;
    
    EXPECT_FALSE(parser.parse(data.data(), data.size()));
}

TEST_F(ElfParserTest, InvalidDataEncoding) {
    std::vector<uint8_t> data(sizeof(Elf64_Ehdr), 0);
    Elf64_Ehdr* hdr = reinterpret_cast<Elf64_Ehdr*>(data.data());
    
    hdr->e_ident[0] = ELFMAG0;
    hdr->e_ident[1] = ELFMAG1;
    hdr->e_ident[2] = ELFMAG2;
    hdr->e_ident[3] = ELFMAG3;
    hdr->e_ident[4] = ELFCLASS64;
    hdr->e_ident[5] = 0;
    
    EXPECT_FALSE(parser.parse(data.data(), data.size()));
}

TEST_F(ElfParserTest, GetSectionData) {
    auto data = createMinimalElf64();
    ASSERT_TRUE(parser.parse(data.data(), data.size()));
    
    auto section_data = parser.getSectionData(".nonexistent");
    EXPECT_TRUE(section_data.empty());
}

TEST_F(ElfParserTest, MultipleParse) {
    auto data1 = createMinimalElf64(true);
    auto data2 = createMinimalElf64(false);
    
    ASSERT_TRUE(parser.parse(data1.data(), data1.size()));
    EXPECT_TRUE(parser.isRiscV());
    
    ASSERT_TRUE(parser.parse(data2.data(), data2.size()));
    EXPECT_TRUE(parser.isX86_64());
}

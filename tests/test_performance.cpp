#include <gtest/gtest.h>
#include <chrono>
#include <vector>
#include <random>
#include "riscv_decoder.h"
#include "x64_encoder.h"
#include "converter.h"
#include "elf_parser.h"
#include "address_mapper.h"
#include "syscall_converter.h"

using namespace riscv_to_x64;

class PerformanceTest : public ::testing::Test {
protected:
    RiscvDecoder decoder;
    X64Encoder encoder;
    Converter converter;
    AddressMapper mapper;
    SyscallConverter syscall_converter;
    
    std::vector<uint32_t> generateRandomInstructions(size_t count) {
        std::vector<uint32_t> instructions;
        std::mt19937 rng(42);
        std::uniform_int_distribution<uint32_t> dist(0, 0xFFFFFFFF);
        
        instructions.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            uint32_t opcode = dist(rng) & 0x7F;
            uint32_t inst;
            
            switch (opcode) {
                case Opcodes::REG:
                case Opcodes::REG_W:
                case Opcodes::IMM:
                case Opcodes::IMM_W:
                case Opcodes::LOAD:
                case Opcodes::STORE:
                case Opcodes::BRANCH:
                    inst = dist(rng);
                    inst = (inst & ~0x7F) | opcode;
                    break;
                default:
                    inst = 0x003100B3;
                    break;
            }
            instructions.push_back(inst);
        }
        return instructions;
    }
    
    std::vector<Section> generateTestSections(size_t count) {
        std::vector<Section> sections;
        for (size_t i = 0; i < count; ++i) {
            Section section;
            section.name = ".text_" + std::to_string(i);
            section.type = SHT_PROGBITS;
            section.flags = SHF_ALLOC | SHF_EXECINSTR;
            section.addr = 0x1000 + i * 0x1000;
            section.size = 0x100;
            sections.push_back(section);
        }
        return sections;
    }
    
    std::vector<Symbol> generateTestSymbols(size_t count) {
        std::vector<Symbol> symbols;
        for (size_t i = 0; i < count; ++i) {
            Symbol symbol;
            symbol.name = "symbol_" + std::to_string(i);
            symbol.value = 0x1000 + i * 0x10;
            symbol.size = 0x10;
            symbol.type = STT_FUNC;
            symbol.bind = STB_GLOBAL;
            symbols.push_back(symbol);
        }
        return symbols;
    }
};

TEST_F(PerformanceTest, DecodePerformance) {
    const size_t instruction_count = 10000;
    auto instructions = generateRandomInstructions(instruction_count);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (const auto& inst : instructions) {
        auto decoded = decoder.decode(inst);
        (void)decoded;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    double instructions_per_second = (double)instruction_count / duration.count() * 1000000;
    
    std::cout << "Decode Performance: " << instruction_count << " instructions in " 
              << duration.count() << " microseconds" << std::endl;
    std::cout << "Rate: " << instructions_per_second << " instructions/second" << std::endl;
    
    EXPECT_LT(duration.count(), 100000);
}

TEST_F(PerformanceTest, EncodePerformance) {
    const size_t instruction_count = 10000;
    auto instructions = generateRandomInstructions(instruction_count);
    
    std::vector<RiscvInstruction> decoded_instructions;
    decoded_instructions.reserve(instruction_count);
    for (const auto& inst : instructions) {
        auto decoded = decoder.decode(inst);
        if (decoded.valid) {
            decoded_instructions.push_back(decoded);
        }
    }
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (const auto& decoded : decoded_instructions) {
        auto encoded = encoder.encode(decoded);
        (void)encoded;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    std::cout << "Encode Performance: " << decoded_instructions.size() << " instructions in " 
              << duration.count() << " microseconds" << std::endl;
    
    EXPECT_LT(duration.count(), 100000);
}

TEST_F(PerformanceTest, FullConversionPerformance) {
    const size_t instruction_count = 10000;
    auto instructions = generateRandomInstructions(instruction_count);
    
    std::vector<uint8_t> riscv_code;
    riscv_code.reserve(instruction_count * 4);
    for (const auto& inst : instructions) {
        riscv_code.push_back(inst & 0xFF);
        riscv_code.push_back((inst >> 8) & 0xFF);
        riscv_code.push_back((inst >> 16) & 0xFF);
        riscv_code.push_back((inst >> 24) & 0xFF);
    }
    
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<uint8_t> x64_code;
    for (size_t i = 0; i < riscv_code.size(); i += 4) {
        std::vector<uint8_t> inst(riscv_code.begin() + i, riscv_code.begin() + i + 4);
        auto converted = converter.convert(inst);
        x64_code.insert(x64_code.end(), converted.begin(), converted.end());
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    std::cout << "Full Conversion Performance: " << instruction_count << " instructions in " 
              << duration.count() << " microseconds" << std::endl;
    
    EXPECT_LT(duration.count(), 200000);
}

TEST_F(PerformanceTest, AddressMappingPerformance) {
    const size_t section_count = 100;
    auto sections = generateTestSections(section_count);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    EXPECT_TRUE(mapper.mapSections(sections));
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    std::cout << "Section Mapping Performance: " << section_count << " sections in " 
              << duration.count() << " microseconds" << std::endl;
    
    EXPECT_LT(duration.count(), 10000);
}

TEST_F(PerformanceTest, SymbolMappingPerformance) {
    const size_t symbol_count = 1000;
    auto sections = generateTestSections(10);
    auto symbols = generateTestSymbols(symbol_count);
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    auto start = std::chrono::high_resolution_clock::now();
    
    EXPECT_TRUE(mapper.mapSymbols(symbols));
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    std::cout << "Symbol Mapping Performance: " << symbol_count << " symbols in " 
              << duration.count() << " microseconds" << std::endl;
    
    EXPECT_LT(duration.count(), 10000);
}

TEST_F(PerformanceTest, SyscallConversionPerformance) {
    const size_t syscall_count = 10000;
    
    std::vector<int64_t> syscalls = {
        RiscVSyscall::READ, RiscVSyscall::WRITE, RiscVSyscall::OPENAT,
        RiscVSyscall::CLOSE, RiscVSyscall::MMAP, RiscVSyscall::MUNMAP,
        RiscVSyscall::EXIT, RiscVSyscall::CLONE, RiscVSyscall::KILL
    };
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (size_t i = 0; i < syscall_count; ++i) {
        int64_t syscall_num = syscalls[i % syscalls.size()];
        auto x64_num = syscall_converter.convertSyscallNumber(syscall_num);
        (void)x64_num;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    std::cout << "Syscall Conversion Performance: " << syscall_count << " syscalls in " 
              << duration.count() << " microseconds" << std::endl;
    
    EXPECT_LT(duration.count(), 10000);
}

TEST_F(PerformanceTest, AddressLookupPerformance) {
    const size_t lookup_count = 10000;
    auto sections = generateTestSections(10);
    
    ASSERT_TRUE(mapper.mapSections(sections));
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (size_t i = 0; i < lookup_count; ++i) {
        uint64_t riscv_addr = 0x1000 + (i % 10) * 0x1000 + (i % 0x100);
        uint64_t x64_addr = mapper.mapRiscVToX64(riscv_addr);
        (void)x64_addr;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    std::cout << "Address Lookup Performance: " << lookup_count << " lookups in " 
              << duration.count() << " microseconds" << std::endl;
    
    EXPECT_LT(duration.count(), 10000);
}

TEST_F(PerformanceTest, MemoryUsageTest) {
    const size_t large_section_count = 1000;
    auto sections = generateTestSections(large_section_count);
    
    EXPECT_TRUE(mapper.mapSections(sections));
    
    const auto& mappings = mapper.getSectionMappings();
    EXPECT_EQ(mappings.size(), large_section_count);
    
    std::cout << "Memory Usage Test: Mapped " << large_section_count << " sections" << std::endl;
    std::cout << "Total code size: " << mapper.getTotalCodeSize() << " bytes" << std::endl;
}

#include <iostream>
#include <cstdint>
#include <vector>
#include "elf_generator.h"

using namespace riscv_to_x64;

int main() {
    ElfGenerator generator;
    
    generator.setEntryPoint(0x401000);
    generator.setVirtualBaseAddress(0x400000);
    
    std::vector<uint8_t> code = {
        0xB8, 0x3C, 0x00, 0x00, 0x00,
        0xBF, 0x00, 0x00, 0x00, 0x00,
        0x0F, 0x05,
        0xB8, 0x01, 0x00, 0x00, 0x00,
        0xBF, 0x2A, 0x00, 0x00, 0x00,
        0x0F, 0x05
    };
    
    generator.addTextSection(code.data(), code.size(), 0x401000);
    
    std::vector<uint8_t> data = {
        'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd', '!', '\n', 0
    };
    
    generator.addDataSection(data.data(), data.size(), 0x402000);
    
    std::vector<uint8_t> buffer = generator.getExecutableBuffer();
    
    std::cout << "Buffer size: " << buffer.size() << std::endl;
    
    std::cout << "\nSection header string table location:" << std::endl;
    uint64_t shoff = *reinterpret_cast<uint64_t*>(&buffer[40]);
    std::cout << "Section header offset: 0x" << std::hex << shoff << std::dec << std::endl;
    
    std::cout << "\nSection headers:" << std::endl;
    for (size_t i = 0; i < 3; ++i) {
        size_t offset = shoff + i * 64;
        uint32_t sh_name = *reinterpret_cast<uint32_t*>(&buffer[offset]);
        uint32_t sh_type = *reinterpret_cast<uint32_t*>(&buffer[offset + 4]);
        std::cout << "Section " << i << ": sh_name=" << sh_name 
                  << ", sh_type=" << sh_type << std::endl;
    }
    
    std::cout << "\nLooking for shstrtab in buffer..." << std::endl;
    for (size_t i = 0; i < buffer.size() - 10; ++i) {
        if (buffer[i] == '.' && buffer[i+1] == 't' && buffer[i+2] == 'e' && 
            buffer[i+3] == 'x' && buffer[i+4] == 't' && buffer[i+5] == 0) {
            std::cout << "Found '.text' at offset 0x" << std::hex << i << std::dec << std::endl;
        }
        if (buffer[i] == '.' && buffer[i+1] == 'd' && buffer[i+2] == 'a' && 
            buffer[i+3] == 't' && buffer[i+4] == 'a' && buffer[i+5] == 0) {
            std::cout << "Found '.data' at offset 0x" << std::hex << i << std::dec << std::endl;
        }
    }
    
    if (generator.generateExecutable("test_executable.elf")) {
        std::cout << "\nSuccessfully generated test_executable.elf" << std::endl;
    } else {
        std::cerr << "Failed to generate executable: " << generator.getLastError() << std::endl;
        return 1;
    }
    
    return 0;
}

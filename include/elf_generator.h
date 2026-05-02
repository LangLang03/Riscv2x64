#ifndef ELF_GENERATOR_H
#define ELF_GENERATOR_H

#include <cstdint>
#include <vector>
#include <string>
#include <memory>
#include "elf_parser.h"

namespace riscv_to_x64 {

struct GeneratedSymbol {
    std::string name;
    uint64_t value;
    uint64_t size;
    uint8_t type;
    uint8_t bind;
    uint16_t shndx;
};

struct GeneratedRelocation {
    uint64_t offset;
    uint32_t type;
    uint32_t symbol_index;
    int64_t addend;
    std::string section_name;
};

struct GeneratedSection {
    std::string name;
    uint32_t type;
    uint64_t flags;
    uint64_t addr;
    uint64_t addralign;
    std::vector<uint8_t> data;
    std::vector<GeneratedRelocation> relocations;
};

class ElfGenerator {
public:
    ElfGenerator();
    ~ElfGenerator();

    void setEntryPoint(uint64_t entry);
    void setVirtualBaseAddress(uint64_t base_addr);

    void addSection(const std::string& name, uint32_t type, uint64_t flags, 
                    const uint8_t* data, size_t size, uint64_t addr = 0, 
                    uint64_t addralign = 16);
    
    void addTextSection(const uint8_t* code, size_t size, uint64_t addr = 0);
    void addDataSection(const uint8_t* data, size_t size, uint64_t addr = 0);
    void addBssSection(size_t size, uint64_t addr = 0);
    void addRodataSection(const uint8_t* data, size_t size, uint64_t addr = 0);

    void addSymbol(const std::string& name, uint64_t value, uint64_t size,
                   uint8_t type, uint8_t bind, uint16_t shndx);
    
    void addRelocation(const std::string& section_name, uint64_t offset,
                       uint32_t type, uint32_t symbol_index, int64_t addend = 0);

    void addRelocationForSymbol(const std::string& section_name, uint64_t offset,
                                uint32_t type, const std::string& symbol_name, 
                                int64_t addend = 0);

    bool generateExecutable(const std::string& filename);
    bool generateObjectFile(const std::string& filename);

    std::vector<uint8_t> getExecutableBuffer();
    std::vector<uint8_t> getObjectFileBuffer();

    void clear();

    std::string getLastError() const;

    static bool writeBufferToFile(const std::string& filename, 
                                   const std::vector<uint8_t>& buffer);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}
#endif

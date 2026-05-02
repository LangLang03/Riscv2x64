#ifndef ADDRESS_MAPPER_H
#define ADDRESS_MAPPER_H

#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include "elf_parser.h"

namespace riscv_to_x64 {

struct AddressRange {
    uint64_t start;
    uint64_t end;
    uint64_t size;
};

struct SectionMapping {
    std::string section_name;
    uint64_t riscv_addr;
    uint64_t x64_addr;
    uint64_t size;
    uint64_t offset;
    bool is_code;
    bool is_data;
};

struct SymbolMapping {
    std::string name;
    uint64_t riscv_addr;
    uint64_t x64_addr;
    uint64_t size;
    uint8_t type;
    uint8_t bind;
    bool is_resolved;
};

struct RelocationEntry {
    uint64_t riscv_offset;
    uint64_t x64_offset;
    uint32_t riscv_type;
    uint32_t x64_type;
    std::string symbol_name;
    int64_t addend;
    int64_t computed_value;
    bool needs_processing;
};

struct MappingConfig {
    uint64_t code_base_addr;
    uint64_t data_base_addr;
    uint64_t stack_base_addr;
    uint64_t heap_base_addr;
    uint64_t page_size;
    bool preserve_relative_offsets;
    bool align_sections;
    uint64_t code_alignment;
    uint64_t data_alignment;
};

class AddressMapper {
public:
    AddressMapper();
    ~AddressMapper();
    
    void setConfig(const MappingConfig& config);
    MappingConfig getConfig() const;
    
    bool initialize(const ElfParser& parser);
    
    bool mapSections(const std::vector<Section>& sections);
    bool mapSymbols(const std::vector<Symbol>& symbols);
    bool processRelocations(const std::vector<Relocation>& relocations);
    
    uint64_t mapRiscVToX64(uint64_t riscv_addr) const;
    uint64_t mapX64ToRiscV(uint64_t x64_addr) const;
    
    uint64_t mapCodeAddress(uint64_t riscv_addr) const;
    uint64_t mapDataAddress(uint64_t riscv_addr) const;
    
    const SectionMapping* getSectionMapping(const std::string& name) const;
    const SymbolMapping* getSymbolMapping(const std::string& name) const;
    const RelocationEntry* getRelocationEntry(size_t index) const;
    
    const std::vector<SectionMapping>& getSectionMappings() const;
    const std::vector<SymbolMapping>& getSymbolMappings() const;
    const std::vector<RelocationEntry>& getRelocationEntries() const;
    
    uint64_t getCodeBaseAddress() const;
    uint64_t getDataBaseAddress() const;
    uint64_t getTotalCodeSize() const;
    uint64_t getTotalDataSize() const;
    
    bool resolveSymbolAddress(const std::string& symbol_name, uint64_t& x64_addr);
    bool resolveRelocation(const RelocationEntry& reloc, uint64_t& resolved_value);
    
    uint32_t convertRelocationType(uint32_t riscv_type) const;
    
    void printMappings() const;
    void printStatistics() const;
    
    std::string getLastError() const;
    
    void clear();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}

#endif

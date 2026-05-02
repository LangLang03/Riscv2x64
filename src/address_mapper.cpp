#include "address_mapper.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>

namespace riscv_to_x64 {

class AddressMapper::Impl {
public:
    Impl();
    ~Impl();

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
    bool mapCodeSection(const Section& section, uint64_t& current_addr);
    bool mapDataSection(const Section& section, uint64_t& current_addr);
    bool processRelocation(const Relocation& reloc, RelocationEntry& entry);

    uint64_t alignAddress(uint64_t addr, uint64_t alignment) const;
    bool isCodeSection(const Section& section) const;
    bool isDataSection(const Section& section) const;

    void setError(const std::string& error);

private:
    MappingConfig config_;
    std::vector<SectionMapping> section_mappings_;
    std::vector<SymbolMapping> symbol_mappings_;
    std::vector<RelocationEntry> relocation_entries_;

    std::unordered_map<std::string, size_t> section_name_index_;
    std::unordered_map<std::string, size_t> symbol_name_index_;
    std::unordered_map<uint64_t, uint64_t> riscv_to_x64_addr_map_;

    uint64_t code_base_;
    uint64_t data_base_;
    uint64_t total_code_size_;
    uint64_t total_data_size_;

    std::string last_error_;
};

AddressMapper::Impl::Impl()
    : code_base_(0x401000)
    , data_base_(0x600000)
    , total_code_size_(0)
    , total_data_size_(0)
{
    config_.code_base_addr = 0x401000;
    config_.data_base_addr = 0x600000;
    config_.stack_base_addr = 0x7FFF0000;
    config_.heap_base_addr = 0x1000000;
    config_.page_size = 0x1000;
    config_.preserve_relative_offsets = true;
    config_.align_sections = true;
    config_.code_alignment = 0x1000;
    config_.data_alignment = 0x1000;
}

AddressMapper::Impl::~Impl() = default;

void AddressMapper::Impl::setConfig(const MappingConfig& config) {
    config_ = config;
    code_base_ = config.code_base_addr;
    data_base_ = config.data_base_addr;
}

MappingConfig AddressMapper::Impl::getConfig() const {
    return config_;
}

bool AddressMapper::Impl::initialize(const ElfParser& parser) {
    clear();

    const auto& sections = parser.getSections();
    const auto& symbols = parser.getSymbols();
    const auto& relocations = parser.getRelocations();

    if (!mapSections(sections)) {
        return false;
    }

    if (!mapSymbols(symbols)) {
        return false;
    }

    if (!processRelocations(relocations)) {
        return false;
    }

    return true;
}

bool AddressMapper::Impl::mapSections(const std::vector<Section>& sections) {
    uint64_t current_code_addr = config_.code_base_addr;
    uint64_t current_data_addr = config_.data_base_addr;

    std::vector<Section> code_sections;
    std::vector<Section> data_sections;

    for (const auto& section : sections) {
        if (section.type == SHT_NULL || section.type == SHT_SYMTAB ||
            section.type == SHT_STRTAB || section.type == SHT_REL ||
            section.type == SHT_RELA) {
            continue;
        }

        if (isCodeSection(section)) {
            code_sections.push_back(section);
        } else if (isDataSection(section)) {
            data_sections.push_back(section);
        }
    }

    std::sort(code_sections.begin(), code_sections.end(),
        [](const Section& a, const Section& b) {
            return a.addr < b.addr;
        });

    std::sort(data_sections.begin(), data_sections.end(),
        [](const Section& a, const Section& b) {
            return a.addr < b.addr;
        });

    for (const auto& section : code_sections) {
        if (!mapCodeSection(section, current_code_addr)) {
            return false;
        }
    }

    for (const auto& section : data_sections) {
        if (!mapDataSection(section, current_data_addr)) {
            return false;
        }
    }

    return true;
}

bool AddressMapper::Impl::mapCodeSection(const Section& section, uint64_t& current_addr) {
    if (config_.align_sections) {
        current_addr = alignAddress(current_addr, config_.code_alignment);
    }

    SectionMapping mapping;
    mapping.section_name = section.name;
    mapping.riscv_addr = section.addr;
    mapping.x64_addr = current_addr;
    mapping.size = section.size;
    mapping.offset = section.offset;
    mapping.is_code = true;
    mapping.is_data = false;

    section_mappings_.push_back(mapping);
    section_name_index_[section.name] = section_mappings_.size() - 1;

    for (uint64_t offset = 0; offset < section.size; ++offset) {
        uint64_t riscv_addr = section.addr + offset;
        uint64_t x64_addr = current_addr + offset;
        riscv_to_x64_addr_map_[riscv_addr] = x64_addr;
    }

    total_code_size_ += section.size;
    current_addr += section.size;

    return true;
}

bool AddressMapper::Impl::mapDataSection(const Section& section, uint64_t& current_addr) {
    if (config_.align_sections) {
        current_addr = alignAddress(current_addr, config_.data_alignment);
    }

    SectionMapping mapping;
    mapping.section_name = section.name;
    mapping.riscv_addr = section.addr;
    mapping.x64_addr = current_addr;
    mapping.size = section.size;
    mapping.offset = section.offset;
    mapping.is_code = false;
    mapping.is_data = true;

    section_mappings_.push_back(mapping);
    section_name_index_[section.name] = section_mappings_.size() - 1;

    for (uint64_t offset = 0; offset < section.size; ++offset) {
        uint64_t riscv_addr = section.addr + offset;
        uint64_t x64_addr = current_addr + offset;
        riscv_to_x64_addr_map_[riscv_addr] = x64_addr;
    }

    total_data_size_ += section.size;
    current_addr += section.size;

    return true;
}

bool AddressMapper::Impl::mapSymbols(const std::vector<Symbol>& symbols) {
    for (const auto& symbol : symbols) {
        if (symbol.name.empty()) {
            continue;
        }

        SymbolMapping mapping;
        mapping.name = symbol.name;
        mapping.riscv_addr = symbol.value;
        mapping.size = symbol.size;
        mapping.type = symbol.type;
        mapping.bind = symbol.bind;
        mapping.is_resolved = false;

        mapping.x64_addr = mapRiscVToX64(symbol.value);
        if (mapping.x64_addr != 0 || symbol.value == 0) {
            mapping.is_resolved = true;
        }

        symbol_mappings_.push_back(mapping);
        symbol_name_index_[symbol.name] = symbol_mappings_.size() - 1;
    }

    return true;
}

bool AddressMapper::Impl::processRelocations(const std::vector<Relocation>& relocations) {
    for (const auto& reloc : relocations) {
        RelocationEntry entry;
        if (!processRelocation(reloc, entry)) {
            return false;
        }
        relocation_entries_.push_back(entry);
    }

    return true;
}

bool AddressMapper::Impl::processRelocation(const Relocation& reloc, RelocationEntry& entry) {
    entry.riscv_offset = reloc.offset;
    entry.x64_offset = mapRiscVToX64(reloc.offset);
    entry.riscv_type = reloc.type;
    entry.x64_type = convertRelocationType(reloc.type);
    entry.symbol_name = reloc.symbol_name;
    entry.addend = reloc.addend;
    entry.computed_value = 0;
    entry.needs_processing = true;

    return true;
}

uint64_t AddressMapper::Impl::mapRiscVToX64(uint64_t riscv_addr) const {
    auto it = riscv_to_x64_addr_map_.find(riscv_addr);
    if (it != riscv_to_x64_addr_map_.end()) {
        return it->second;
    }

    for (const auto& mapping : section_mappings_) {
        if (riscv_addr >= mapping.riscv_addr &&
            riscv_addr < mapping.riscv_addr + mapping.size) {
            uint64_t offset = riscv_addr - mapping.riscv_addr;
            return mapping.x64_addr + offset;
        }
    }

    return 0;
}

uint64_t AddressMapper::Impl::mapX64ToRiscV(uint64_t x64_addr) const {
    for (const auto& mapping : section_mappings_) {
        if (x64_addr >= mapping.x64_addr &&
            x64_addr < mapping.x64_addr + mapping.size) {
            uint64_t offset = x64_addr - mapping.x64_addr;
            return mapping.riscv_addr + offset;
        }
    }

    return 0;
}

uint64_t AddressMapper::Impl::mapCodeAddress(uint64_t riscv_addr) const {
    for (const auto& mapping : section_mappings_) {
        if (mapping.is_code &&
            riscv_addr >= mapping.riscv_addr &&
            riscv_addr < mapping.riscv_addr + mapping.size) {
            uint64_t offset = riscv_addr - mapping.riscv_addr;
            return mapping.x64_addr + offset;
        }
    }

    return mapRiscVToX64(riscv_addr);
}

uint64_t AddressMapper::Impl::mapDataAddress(uint64_t riscv_addr) const {
    for (const auto& mapping : section_mappings_) {
        if (mapping.is_data &&
            riscv_addr >= mapping.riscv_addr &&
            riscv_addr < mapping.riscv_addr + mapping.size) {
            uint64_t offset = riscv_addr - mapping.riscv_addr;
            return mapping.x64_addr + offset;
        }
    }

    return mapRiscVToX64(riscv_addr);
}

const SectionMapping* AddressMapper::Impl::getSectionMapping(const std::string& name) const {
    auto it = section_name_index_.find(name);
    if (it != section_name_index_.end()) {
        return &section_mappings_[it->second];
    }
    return nullptr;
}

const SymbolMapping* AddressMapper::Impl::getSymbolMapping(const std::string& name) const {
    auto it = symbol_name_index_.find(name);
    if (it != symbol_name_index_.end()) {
        return &symbol_mappings_[it->second];
    }
    return nullptr;
}

const RelocationEntry* AddressMapper::Impl::getRelocationEntry(size_t index) const {
    if (index < relocation_entries_.size()) {
        return &relocation_entries_[index];
    }
    return nullptr;
}

const std::vector<SectionMapping>& AddressMapper::Impl::getSectionMappings() const {
    return section_mappings_;
}

const std::vector<SymbolMapping>& AddressMapper::Impl::getSymbolMappings() const {
    return symbol_mappings_;
}

const std::vector<RelocationEntry>& AddressMapper::Impl::getRelocationEntries() const {
    return relocation_entries_;
}

uint64_t AddressMapper::Impl::getCodeBaseAddress() const {
    return code_base_;
}

uint64_t AddressMapper::Impl::getDataBaseAddress() const {
    return data_base_;
}

uint64_t AddressMapper::Impl::getTotalCodeSize() const {
    return total_code_size_;
}

uint64_t AddressMapper::Impl::getTotalDataSize() const {
    return total_data_size_;
}

bool AddressMapper::Impl::resolveSymbolAddress(const std::string& symbol_name, uint64_t& x64_addr) {
    const SymbolMapping* mapping = getSymbolMapping(symbol_name);
    if (mapping && mapping->is_resolved) {
        x64_addr = mapping->x64_addr;
        return true;
    }

    x64_addr = 0;
    return false;
}

bool AddressMapper::Impl::resolveRelocation(const RelocationEntry& reloc, uint64_t& resolved_value) {
    uint64_t symbol_addr = 0;

    if (!reloc.symbol_name.empty()) {
        if (!resolveSymbolAddress(reloc.symbol_name, symbol_addr)) {
            setError("Cannot resolve symbol: " + reloc.symbol_name);
            return false;
        }
    }

    switch (reloc.riscv_type) {
        case R_RISCV_32:
        case R_RISCV_64:
            resolved_value = symbol_addr + reloc.addend;
            break;

        case R_RISCV_BRANCH:
        case R_RISCV_JAL:
            resolved_value = symbol_addr + reloc.addend - reloc.x64_offset;
            break;

        case R_RISCV_CALL:
        case R_RISCV_CALL_PLT:
            resolved_value = symbol_addr + reloc.addend;
            break;

        case R_RISCV_PCREL_HI20:
        case R_RISCV_PCREL_LO12_I:
        case R_RISCV_PCREL_LO12_S:
            resolved_value = symbol_addr + reloc.addend - reloc.x64_offset;
            break;

        case R_RISCV_HI20:
        case R_RISCV_LO12_I:
        case R_RISCV_LO12_S:
            resolved_value = symbol_addr + reloc.addend;
            break;

        default:
            resolved_value = symbol_addr + reloc.addend;
            break;
    }

    return true;
}

uint32_t AddressMapper::Impl::convertRelocationType(uint32_t riscv_type) const {
    switch (riscv_type) {
        case R_RISCV_32:
            return R_X86_64_32;

        case R_RISCV_64:
            return R_X86_64_64;

        case R_RISCV_BRANCH:
        case R_RISCV_JAL:
        case R_RISCV_CALL:
        case R_RISCV_CALL_PLT:
            return R_X86_64_PC32;

        case R_RISCV_PCREL_HI20:
        case R_RISCV_PCREL_LO12_I:
        case R_RISCV_PCREL_LO12_S:
            return R_X86_64_PC32;

        default:
            return R_X86_64_NONE;
    }
}

void AddressMapper::Impl::printMappings() const {
    std::cout << "\n=== Section Mappings ===\n";
    std::cout << "Section            RISC-V Addr      X64 Addr        Size\n";
    std::cout << std::hex << std::setfill('0');

    for (const auto& mapping : section_mappings_) {
        std::cout << std::left << std::setw(18) << mapping.section_name
                  << " 0x" << std::setw(12) << mapping.riscv_addr
                  << " 0x" << std::setw(12) << mapping.x64_addr
                  << " 0x" << std::setw(12) << mapping.size
                  << (mapping.is_code ? " (code)" : " (data)")
                  << "\n";
    }

    std::cout << "\n=== Symbol Mappings ===\n";
    std::cout << "Symbol                    RISC-V Addr      X64 Addr        Size\n";

    for (const auto& mapping : symbol_mappings_) {
        if (!mapping.name.empty()) {
            std::cout << std::left << std::setw(24) << mapping.name
                      << " 0x" << std::setw(12) << mapping.riscv_addr
                      << " 0x" << std::setw(12) << mapping.x64_addr
                      << " 0x" << std::setw(8) << mapping.size
                      << (mapping.is_resolved ? " (resolved)" : " (unresolved)")
                      << "\n";
        }
    }

    std::cout << "\n=== Relocation Entries ===\n";
    std::cout << "RISC-V Offset     X64 Offset       Type                 Symbol\n";

    for (const auto& entry : relocation_entries_) {
        std::cout << "0x" << std::setw(12) << entry.riscv_offset
                  << " 0x" << std::setw(12) << entry.x64_offset
                  << " " << std::setw(18) << entry.symbol_name
                  << " " << std::dec << entry.riscv_type << "->" << entry.x64_type
                  << "\n";
    }

    std::cout << std::dec;
}

void AddressMapper::Impl::printStatistics() const {
    std::cout << "\n=== Address Mapping Statistics ===\n";
    std::cout << "Code Base Address:  0x" << std::hex << code_base_ << "\n";
    std::cout << "Data Base Address:  0x" << data_base_ << "\n";
    std::cout << "Total Code Size:    0x" << total_code_size_ << " bytes\n";
    std::cout << "Total Data Size:    0x" << total_data_size_ << " bytes\n";
    std::cout << "Section Mappings:   " << std::dec << section_mappings_.size() << "\n";
    std::cout << "Symbol Mappings:    " << symbol_mappings_.size() << "\n";
    std::cout << "Relocation Entries: " << relocation_entries_.size() << "\n";
    std::cout << "Address Map Size:   " << riscv_to_x64_addr_map_.size() << "\n";
}

std::string AddressMapper::Impl::getLastError() const {
    return last_error_;
}

void AddressMapper::Impl::clear() {
    section_mappings_.clear();
    symbol_mappings_.clear();
    relocation_entries_.clear();
    section_name_index_.clear();
    symbol_name_index_.clear();
    riscv_to_x64_addr_map_.clear();
    total_code_size_ = 0;
    total_data_size_ = 0;
    last_error_.clear();
}

uint64_t AddressMapper::Impl::alignAddress(uint64_t addr, uint64_t alignment) const {
    if (alignment == 0) return addr;
    return (addr + alignment - 1) & ~(alignment - 1);
}

bool AddressMapper::Impl::isCodeSection(const Section& section) const {
    return (section.flags & SHF_EXECINSTR) != 0;
}

bool AddressMapper::Impl::isDataSection(const Section& section) const {
    return (section.flags & SHF_ALLOC) != 0 && (section.flags & SHF_EXECINSTR) == 0;
}

void AddressMapper::Impl::setError(const std::string& error) {
    last_error_ = error;
}

AddressMapper::AddressMapper() : pImpl(std::make_unique<Impl>()) {}

AddressMapper::~AddressMapper() = default;

void AddressMapper::setConfig(const MappingConfig& config) {
    pImpl->setConfig(config);
}

MappingConfig AddressMapper::getConfig() const {
    return pImpl->getConfig();
}

bool AddressMapper::initialize(const ElfParser& parser) {
    return pImpl->initialize(parser);
}

bool AddressMapper::mapSections(const std::vector<Section>& sections) {
    return pImpl->mapSections(sections);
}

bool AddressMapper::mapSymbols(const std::vector<Symbol>& symbols) {
    return pImpl->mapSymbols(symbols);
}

bool AddressMapper::processRelocations(const std::vector<Relocation>& relocations) {
    return pImpl->processRelocations(relocations);
}

uint64_t AddressMapper::mapRiscVToX64(uint64_t riscv_addr) const {
    return pImpl->mapRiscVToX64(riscv_addr);
}

uint64_t AddressMapper::mapX64ToRiscV(uint64_t x64_addr) const {
    return pImpl->mapX64ToRiscV(x64_addr);
}

uint64_t AddressMapper::mapCodeAddress(uint64_t riscv_addr) const {
    return pImpl->mapCodeAddress(riscv_addr);
}

uint64_t AddressMapper::mapDataAddress(uint64_t riscv_addr) const {
    return pImpl->mapDataAddress(riscv_addr);
}

const SectionMapping* AddressMapper::getSectionMapping(const std::string& name) const {
    return pImpl->getSectionMapping(name);
}

const SymbolMapping* AddressMapper::getSymbolMapping(const std::string& name) const {
    return pImpl->getSymbolMapping(name);
}

const RelocationEntry* AddressMapper::getRelocationEntry(size_t index) const {
    return pImpl->getRelocationEntry(index);
}

const std::vector<SectionMapping>& AddressMapper::getSectionMappings() const {
    return pImpl->getSectionMappings();
}

const std::vector<SymbolMapping>& AddressMapper::getSymbolMappings() const {
    return pImpl->getSymbolMappings();
}

const std::vector<RelocationEntry>& AddressMapper::getRelocationEntries() const {
    return pImpl->getRelocationEntries();
}

uint64_t AddressMapper::getCodeBaseAddress() const {
    return pImpl->getCodeBaseAddress();
}

uint64_t AddressMapper::getDataBaseAddress() const {
    return pImpl->getDataBaseAddress();
}

uint64_t AddressMapper::getTotalCodeSize() const {
    return pImpl->getTotalCodeSize();
}

uint64_t AddressMapper::getTotalDataSize() const {
    return pImpl->getTotalDataSize();
}

bool AddressMapper::resolveSymbolAddress(const std::string& symbol_name, uint64_t& x64_addr) {
    return pImpl->resolveSymbolAddress(symbol_name, x64_addr);
}

bool AddressMapper::resolveRelocation(const RelocationEntry& reloc, uint64_t& resolved_value) {
    return pImpl->resolveRelocation(reloc, resolved_value);
}

uint32_t AddressMapper::convertRelocationType(uint32_t riscv_type) const {
    return pImpl->convertRelocationType(riscv_type);
}

void AddressMapper::printMappings() const {
    pImpl->printMappings();
}

void AddressMapper::printStatistics() const {
    pImpl->printStatistics();
}

std::string AddressMapper::getLastError() const {
    return pImpl->getLastError();
}

void AddressMapper::clear() {
    pImpl->clear();
}

}

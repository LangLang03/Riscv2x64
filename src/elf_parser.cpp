#include "elf_parser.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstring>

namespace riscv_to_x64 {

class ElfParser::Impl {
public:
    Impl();
    ~Impl();

    bool parse(const std::string& filename);
    bool parse(const uint8_t* data, size_t size);
    
    const ElfInfo& getElfInfo() const { return elf_info_; }
    const std::vector<Section>& getSections() const { return sections_; }
    const std::vector<Segment>& getSegments() const { return segments_; }
    const std::vector<Symbol>& getSymbols() const { return symbols_; }
    const std::vector<Relocation>& getRelocations() const { return relocations_; }
    
    const Section* getSection(const std::string& name) const;
    const Section* getTextSection() const;
    const Section* getDataSection() const;
    const Section* getBssSection() const;
    const Section* getSymtabSection() const;
    const Section* getStrtabSection() const;
    
    std::vector<uint8_t> getSectionData(const std::string& name) const;
    std::string getSectionName(uint32_t name_offset) const;
    std::string getSymbolName(uint32_t name_offset) const;
    
    bool isRiscV() const;
    bool isX86_64() const;
    bool is32Bit() const;
    bool is64Bit() const;
    
    std::string getLastError() const { return last_error_; }
    
    void printHeader() const;
    void printSections() const;
    void printSegments() const;
    void printSymbols() const;
    void printRelocations() const;

private:
    bool parseHeader();
    bool parseProgramHeaders();
    bool parseSectionHeaders();
    bool parseSymbols();
    bool parseRelocations();
    
    bool validateElf();
    void setError(const std::string& error);
    
    uint16_t readUint16(const uint8_t* data) const;
    uint32_t readUint32(const uint8_t* data) const;
    uint64_t readUint64(const uint8_t* data) const;
    
    std::string getSectionTypeName(uint32_t type) const;
    std::string getSegmentTypeName(uint32_t type) const;
    std::string getSymbolTypeName(uint8_t type) const;
    std::string getSymbolBindName(uint8_t bind) const;
    std::string getRelocationTypeName(uint32_t type) const;

private:
    std::vector<uint8_t> file_data_;
    ElfInfo elf_info_;
    std::vector<Section> sections_;
    std::vector<Segment> segments_;
    std::vector<Symbol> symbols_;
    std::vector<Relocation> relocations_;
    std::string last_error_;
    
    const uint8_t* shstrtab_data_;
    size_t shstrtab_size_;
    const uint8_t* strtab_data_;
    size_t strtab_size_;
};

ElfParser::ElfParser() : pImpl(std::make_unique<Impl>()) {}
ElfParser::~ElfParser() = default;

bool ElfParser::parse(const std::string& filename) {
    return pImpl->parse(filename);
}

bool ElfParser::parse(const uint8_t* data, size_t size) {
    return pImpl->parse(data, size);
}

const ElfInfo& ElfParser::getElfInfo() const {
    return pImpl->getElfInfo();
}

const std::vector<Section>& ElfParser::getSections() const {
    return pImpl->getSections();
}

const std::vector<Segment>& ElfParser::getSegments() const {
    return pImpl->getSegments();
}

const std::vector<Symbol>& ElfParser::getSymbols() const {
    return pImpl->getSymbols();
}

const std::vector<Relocation>& ElfParser::getRelocations() const {
    return pImpl->getRelocations();
}

const Section* ElfParser::getSection(const std::string& name) const {
    return pImpl->getSection(name);
}

const Section* ElfParser::getTextSection() const {
    return pImpl->getTextSection();
}

const Section* ElfParser::getDataSection() const {
    return pImpl->getDataSection();
}

const Section* ElfParser::getBssSection() const {
    return pImpl->getBssSection();
}

const Section* ElfParser::getSymtabSection() const {
    return pImpl->getSymtabSection();
}

const Section* ElfParser::getStrtabSection() const {
    return pImpl->getStrtabSection();
}

std::vector<uint8_t> ElfParser::getSectionData(const std::string& name) const {
    return pImpl->getSectionData(name);
}

std::string ElfParser::getSectionName(uint32_t name_offset) const {
    return pImpl->getSectionName(name_offset);
}

std::string ElfParser::getSymbolName(uint32_t name_offset) const {
    return pImpl->getSymbolName(name_offset);
}

bool ElfParser::isRiscV() const {
    return pImpl->isRiscV();
}

bool ElfParser::isX86_64() const {
    return pImpl->isX86_64();
}

bool ElfParser::is32Bit() const {
    return pImpl->is32Bit();
}

bool ElfParser::is64Bit() const {
    return pImpl->is64Bit();
}

std::string ElfParser::getLastError() const {
    return pImpl->getLastError();
}

void ElfParser::printHeader() const {
    pImpl->printHeader();
}

void ElfParser::printSections() const {
    pImpl->printSections();
}

void ElfParser::printSegments() const {
    pImpl->printSegments();
}

void ElfParser::printSymbols() const {
    pImpl->printSymbols();
}

void ElfParser::printRelocations() const {
    pImpl->printRelocations();
}

ElfParser::Impl::Impl() 
    : shstrtab_data_(nullptr), shstrtab_size_(0)
    , strtab_data_(nullptr), strtab_size_(0) {
    elf_info_.is_valid = false;
}

ElfParser::Impl::~Impl() = default;

bool ElfParser::Impl::parse(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        setError("Failed to open file: " + filename);
        return false;
    }
    
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    file_data_.resize(size);
    if (!file.read(reinterpret_cast<char*>(file_data_.data()), size)) {
        setError("Failed to read file: " + filename);
        return false;
    }
    
    return parse(file_data_.data(), file_data_.size());
}

bool ElfParser::Impl::parse(const uint8_t* data, size_t size) {
    if (size < sizeof(Elf64_Ehdr)) {
        setError("File too small to be an ELF file");
        return false;
    }
    
    file_data_.assign(data, data + size);
    
    if (!validateElf()) {
        return false;
    }
    
    if (!parseHeader()) {
        return false;
    }
    
    if (!parseProgramHeaders()) {
        return false;
    }
    
    if (!parseSectionHeaders()) {
        return false;
    }
    
    if (!parseSymbols()) {
        return false;
    }
    
    if (!parseRelocations()) {
        return false;
    }
    
    elf_info_.is_valid = true;
    return true;
}

bool ElfParser::Impl::validateElf() {
    if (file_data_.size() < EI_NIDENT) {
        setError("File too small");
        return false;
    }
    
    if (file_data_[0] != ELFMAG0 || file_data_[1] != ELFMAG1 ||
        file_data_[2] != ELFMAG2 || file_data_[3] != ELFMAG3) {
        setError("Invalid ELF magic number");
        return false;
    }
    
    uint8_t elf_class = file_data_[4];
    if (elf_class != ELFCLASS32 && elf_class != ELFCLASS64) {
        setError("Unsupported ELF class: " + std::to_string(elf_class));
        return false;
    }
    
    uint8_t data_encoding = file_data_[5];
    if (data_encoding != ELFDATA2LSB && data_encoding != ELFDATA2MSB) {
        setError("Unsupported data encoding: " + std::to_string(data_encoding));
        return false;
    }
    
    return true;
}

bool ElfParser::Impl::parseHeader() {
    elf_info_.elf_class = file_data_[4];
    elf_info_.data_encoding = file_data_[5];
    
    if (is64Bit()) {
        if (file_data_.size() < sizeof(Elf64_Ehdr)) {
            setError("File too small for 64-bit ELF header");
            return false;
        }
        
        const Elf64_Ehdr* header = reinterpret_cast<const Elf64_Ehdr*>(file_data_.data());
        elf_info_.type = readUint16(reinterpret_cast<const uint8_t*>(&header->e_type));
        elf_info_.machine = readUint16(reinterpret_cast<const uint8_t*>(&header->e_machine));
        elf_info_.version = readUint32(reinterpret_cast<const uint8_t*>(&header->e_version));
        elf_info_.entry = readUint64(reinterpret_cast<const uint8_t*>(&header->e_entry));
        elf_info_.flags = readUint32(reinterpret_cast<const uint8_t*>(&header->e_flags));
    } else {
        if (file_data_.size() < sizeof(Elf32_Ehdr)) {
            setError("File too small for 32-bit ELF header");
            return false;
        }
        
        const Elf32_Ehdr* header = reinterpret_cast<const Elf32_Ehdr*>(file_data_.data());
        elf_info_.type = readUint16(reinterpret_cast<const uint8_t*>(&header->e_type));
        elf_info_.machine = readUint16(reinterpret_cast<const uint8_t*>(&header->e_machine));
        elf_info_.version = readUint32(reinterpret_cast<const uint8_t*>(&header->e_version));
        elf_info_.entry = readUint32(reinterpret_cast<const uint8_t*>(&header->e_entry));
        elf_info_.flags = readUint32(reinterpret_cast<const uint8_t*>(&header->e_flags));
    }
    
    return true;
}

bool ElfParser::Impl::parseProgramHeaders() {
    uint64_t phoff;
    uint16_t phentsize;
    uint16_t phnum;
    
    if (is64Bit()) {
        const Elf64_Ehdr* header = reinterpret_cast<const Elf64_Ehdr*>(file_data_.data());
        phoff = readUint64(reinterpret_cast<const uint8_t*>(&header->e_phoff));
        phentsize = readUint16(reinterpret_cast<const uint8_t*>(&header->e_phentsize));
        phnum = readUint16(reinterpret_cast<const uint8_t*>(&header->e_phnum));
    } else {
        const Elf32_Ehdr* header = reinterpret_cast<const Elf32_Ehdr*>(file_data_.data());
        phoff = readUint32(reinterpret_cast<const uint8_t*>(&header->e_phoff));
        phentsize = readUint16(reinterpret_cast<const uint8_t*>(&header->e_phentsize));
        phnum = readUint16(reinterpret_cast<const uint8_t*>(&header->e_phnum));
    }
    
    if (phoff == 0 || phnum == 0) {
        return true;
    }
    
    if (phoff + phnum * phentsize > file_data_.size()) {
        setError("Invalid program header table");
        return false;
    }
    
    segments_.reserve(phnum);
    
    for (uint16_t i = 0; i < phnum; ++i) {
        size_t offset = phoff + i * phentsize;
        Segment segment;
        
        if (is64Bit()) {
            const Elf64_Phdr* phdr = reinterpret_cast<const Elf64_Phdr*>(file_data_.data() + offset);
            segment.type = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_type));
            segment.flags = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_flags));
            segment.offset = readUint64(reinterpret_cast<const uint8_t*>(&phdr->p_offset));
            segment.vaddr = readUint64(reinterpret_cast<const uint8_t*>(&phdr->p_vaddr));
            segment.paddr = readUint64(reinterpret_cast<const uint8_t*>(&phdr->p_paddr));
            segment.filesz = readUint64(reinterpret_cast<const uint8_t*>(&phdr->p_filesz));
            segment.memsz = readUint64(reinterpret_cast<const uint8_t*>(&phdr->p_memsz));
            segment.align = readUint64(reinterpret_cast<const uint8_t*>(&phdr->p_align));
        } else {
            const Elf32_Phdr* phdr = reinterpret_cast<const Elf32_Phdr*>(file_data_.data() + offset);
            segment.type = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_type));
            segment.offset = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_offset));
            segment.vaddr = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_vaddr));
            segment.paddr = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_paddr));
            segment.filesz = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_filesz));
            segment.memsz = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_memsz));
            segment.flags = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_flags));
            segment.align = readUint32(reinterpret_cast<const uint8_t*>(&phdr->p_align));
        }
        
        if (segment.offset + segment.filesz <= file_data_.size()) {
            segment.data.assign(file_data_.begin() + segment.offset,
                              file_data_.begin() + segment.offset + segment.filesz);
        }
        
        segments_.push_back(segment);
    }
    
    return true;
}

bool ElfParser::Impl::parseSectionHeaders() {
    uint64_t shoff;
    uint16_t shentsize;
    uint16_t shnum;
    uint16_t shstrndx;
    
    if (is64Bit()) {
        const Elf64_Ehdr* header = reinterpret_cast<const Elf64_Ehdr*>(file_data_.data());
        shoff = readUint64(reinterpret_cast<const uint8_t*>(&header->e_shoff));
        shentsize = readUint16(reinterpret_cast<const uint8_t*>(&header->e_shentsize));
        shnum = readUint16(reinterpret_cast<const uint8_t*>(&header->e_shnum));
        shstrndx = readUint16(reinterpret_cast<const uint8_t*>(&header->e_shstrndx));
    } else {
        const Elf32_Ehdr* header = reinterpret_cast<const Elf32_Ehdr*>(file_data_.data());
        shoff = readUint32(reinterpret_cast<const uint8_t*>(&header->e_shoff));
        shentsize = readUint16(reinterpret_cast<const uint8_t*>(&header->e_shentsize));
        shnum = readUint16(reinterpret_cast<const uint8_t*>(&header->e_shnum));
        shstrndx = readUint16(reinterpret_cast<const uint8_t*>(&header->e_shstrndx));
    }
    
    if (shoff == 0 || shnum == 0) {
        return true;
    }
    
    if (shoff + shnum * shentsize > file_data_.size()) {
        setError("Invalid section header table");
        return false;
    }
    
    if (shstrndx < shnum) {
        size_t strtab_offset = shoff + shstrndx * shentsize;
        if (is64Bit()) {
            const Elf64_Shdr* shdr = reinterpret_cast<const Elf64_Shdr*>(file_data_.data() + strtab_offset);
            uint64_t strtab_off = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_offset));
            shstrtab_size_ = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_size));
            shstrtab_data_ = file_data_.data() + strtab_off;
        } else {
            const Elf32_Shdr* shdr = reinterpret_cast<const Elf32_Shdr*>(file_data_.data() + strtab_offset);
            uint32_t strtab_off = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_offset));
            shstrtab_size_ = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_size));
            shstrtab_data_ = file_data_.data() + strtab_off;
        }
    }
    
    sections_.reserve(shnum);
    
    for (uint16_t i = 0; i < shnum; ++i) {
        size_t offset = shoff + i * shentsize;
        Section section;
        section.index = i;
        
        if (is64Bit()) {
            const Elf64_Shdr* shdr = reinterpret_cast<const Elf64_Shdr*>(file_data_.data() + offset);
            section.name = getSectionName(readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_name)));
            section.type = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_type));
            section.flags = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_flags));
            section.addr = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_addr));
            section.offset = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_offset));
            section.size = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_size));
            section.link = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_link));
            section.info = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_info));
            section.addralign = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_addralign));
            section.entsize = readUint64(reinterpret_cast<const uint8_t*>(&shdr->sh_entsize));
        } else {
            const Elf32_Shdr* shdr = reinterpret_cast<const Elf32_Shdr*>(file_data_.data() + offset);
            section.name = getSectionName(readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_name)));
            section.type = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_type));
            section.flags = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_flags));
            section.addr = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_addr));
            section.offset = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_offset));
            section.size = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_size));
            section.link = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_link));
            section.info = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_info));
            section.addralign = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_addralign));
            section.entsize = readUint32(reinterpret_cast<const uint8_t*>(&shdr->sh_entsize));
        }
        
        if (section.type != SHT_NOBITS && section.offset + section.size <= file_data_.size()) {
            section.data.assign(file_data_.begin() + section.offset,
                              file_data_.begin() + section.offset + section.size);
        }
        
        sections_.push_back(section);
    }
    
    return true;
}

bool ElfParser::Impl::parseSymbols() {
    const Section* symtab = getSymtabSection();
    if (!symtab) {
        return true;
    }
    
    if (symtab->link < sections_.size()) {
        const Section& strtab = sections_[symtab->link];
        strtab_data_ = strtab.data.data();
        strtab_size_ = strtab.data.size();
    }
    
    size_t sym_size = is64Bit() ? sizeof(Elf64_Sym) : sizeof(Elf32_Sym);
    if (symtab->entsize != 0) {
        sym_size = symtab->entsize;
    }
    
    size_t num_symbols = symtab->size / sym_size;
    symbols_.reserve(num_symbols);
    
    for (size_t i = 0; i < num_symbols; ++i) {
        size_t offset = i * sym_size;
        Symbol symbol;
        symbol.index = static_cast<int>(i);
        
        if (is64Bit()) {
            const Elf64_Sym* sym = reinterpret_cast<const Elf64_Sym*>(symtab->data.data() + offset);
            symbol.name = getSymbolName(readUint32(reinterpret_cast<const uint8_t*>(&sym->st_name)));
            symbol.value = readUint64(reinterpret_cast<const uint8_t*>(&sym->st_value));
            symbol.size = readUint64(reinterpret_cast<const uint8_t*>(&sym->st_size));
            symbol.type = sym->st_info & 0xf;
            symbol.bind = sym->st_info >> 4;
            symbol.shndx = readUint16(reinterpret_cast<const uint8_t*>(&sym->st_shndx));
        } else {
            const Elf32_Sym* sym = reinterpret_cast<const Elf32_Sym*>(symtab->data.data() + offset);
            symbol.name = getSymbolName(readUint32(reinterpret_cast<const uint8_t*>(&sym->st_name)));
            symbol.value = readUint32(reinterpret_cast<const uint8_t*>(&sym->st_value));
            symbol.size = readUint32(reinterpret_cast<const uint8_t*>(&sym->st_size));
            symbol.type = sym->st_info & 0xf;
            symbol.bind = sym->st_info >> 4;
            symbol.shndx = readUint16(reinterpret_cast<const uint8_t*>(&sym->st_shndx));
        }
        
        symbols_.push_back(symbol);
    }
    
    return true;
}

bool ElfParser::Impl::parseRelocations() {
    for (const auto& section : sections_) {
        if (section.type == SHT_REL || section.type == SHT_RELA) {
            bool has_addend = (section.type == SHT_RELA);
            size_t rel_size = is64Bit() ? 
                (has_addend ? sizeof(Elf64_Rela) : sizeof(Elf64_Rel)) :
                (has_addend ? sizeof(Elf32_Rela) : sizeof(Elf32_Rel));
            
            if (section.entsize != 0) {
                rel_size = section.entsize;
            }
            
            size_t num_rels = section.size / rel_size;
            
            for (size_t i = 0; i < num_rels; ++i) {
                size_t offset = i * rel_size;
                Relocation reloc;
                
                if (is64Bit()) {
                    if (has_addend) {
                        const Elf64_Rela* rel = reinterpret_cast<const Elf64_Rela*>(section.data.data() + offset);
                        reloc.offset = readUint64(reinterpret_cast<const uint8_t*>(&rel->r_offset));
                        uint64_t info = readUint64(reinterpret_cast<const uint8_t*>(&rel->r_info));
                        reloc.symbol_index = info >> 32;
                        reloc.type = info & 0xffffffff;
                        reloc.addend = rel->r_addend;
                    } else {
                        const Elf64_Rel* rel = reinterpret_cast<const Elf64_Rel*>(section.data.data() + offset);
                        reloc.offset = readUint64(reinterpret_cast<const uint8_t*>(&rel->r_offset));
                        uint64_t info = readUint64(reinterpret_cast<const uint8_t*>(&rel->r_info));
                        reloc.symbol_index = info >> 32;
                        reloc.type = info & 0xffffffff;
                        reloc.addend = 0;
                    }
                } else {
                    if (has_addend) {
                        const Elf32_Rela* rel = reinterpret_cast<const Elf32_Rela*>(section.data.data() + offset);
                        reloc.offset = readUint32(reinterpret_cast<const uint8_t*>(&rel->r_offset));
                        uint32_t info = readUint32(reinterpret_cast<const uint8_t*>(&rel->r_info));
                        reloc.symbol_index = info >> 8;
                        reloc.type = info & 0xff;
                        reloc.addend = rel->r_addend;
                    } else {
                        const Elf32_Rel* rel = reinterpret_cast<const Elf32_Rel*>(section.data.data() + offset);
                        reloc.offset = readUint32(reinterpret_cast<const uint8_t*>(&rel->r_offset));
                        uint32_t info = readUint32(reinterpret_cast<const uint8_t*>(&rel->r_info));
                        reloc.symbol_index = info >> 8;
                        reloc.type = info & 0xff;
                        reloc.addend = 0;
                    }
                }
                
                if (reloc.symbol_index < symbols_.size()) {
                    reloc.symbol_name = symbols_[reloc.symbol_index].name;
                }
                
                relocations_.push_back(reloc);
            }
        }
    }
    
    return true;
}

const Section* ElfParser::Impl::getSection(const std::string& name) const {
    for (const auto& section : sections_) {
        if (section.name == name) {
            return &section;
        }
    }
    return nullptr;
}

const Section* ElfParser::Impl::getTextSection() const {
    return getSection(".text");
}

const Section* ElfParser::Impl::getDataSection() const {
    const Section* data = getSection(".data");
    if (data) return data;
    return getSection(".rodata");
}

const Section* ElfParser::Impl::getBssSection() const {
    return getSection(".bss");
}

const Section* ElfParser::Impl::getSymtabSection() const {
    const Section* symtab = getSection(".symtab");
    if (symtab) return symtab;
    return getSection(".dynsym");
}

const Section* ElfParser::Impl::getStrtabSection() const {
    const Section* strtab = getSection(".strtab");
    if (strtab) return strtab;
    return getSection(".dynstr");
}

std::vector<uint8_t> ElfParser::Impl::getSectionData(const std::string& name) const {
    const Section* section = getSection(name);
    if (section) {
        return section->data;
    }
    return {};
}

std::string ElfParser::Impl::getSectionName(uint32_t name_offset) const {
    if (!shstrtab_data_ || name_offset >= shstrtab_size_) {
        return "";
    }
    return std::string(reinterpret_cast<const char*>(shstrtab_data_ + name_offset));
}

std::string ElfParser::Impl::getSymbolName(uint32_t name_offset) const {
    if (!strtab_data_ || name_offset >= strtab_size_) {
        return "";
    }
    return std::string(reinterpret_cast<const char*>(strtab_data_ + name_offset));
}

bool ElfParser::Impl::isRiscV() const {
    return elf_info_.machine == EM_RISCV;
}

bool ElfParser::Impl::isX86_64() const {
    return elf_info_.machine == EM_X86_64;
}

bool ElfParser::Impl::is32Bit() const {
    return elf_info_.elf_class == ELFCLASS32;
}

bool ElfParser::Impl::is64Bit() const {
    return elf_info_.elf_class == ELFCLASS64;
}

void ElfParser::Impl::setError(const std::string& error) {
    last_error_ = error;
    elf_info_.error_message = error;
    elf_info_.is_valid = false;
}

uint16_t ElfParser::Impl::readUint16(const uint8_t* data) const {
    if (elf_info_.data_encoding == ELFDATA2LSB) {
        return static_cast<uint16_t>(data[0] | (data[1] << 8));
    } else {
        return static_cast<uint16_t>((data[0] << 8) | data[1]);
    }
}

uint32_t ElfParser::Impl::readUint32(const uint8_t* data) const {
    if (elf_info_.data_encoding == ELFDATA2LSB) {
        return static_cast<uint32_t>(data[0] | (data[1] << 8) | 
                                     (data[2] << 16) | (data[3] << 24));
    } else {
        return static_cast<uint32_t>((data[0] << 24) | (data[1] << 16) | 
                                     (data[2] << 8) | data[3]);
    }
}

uint64_t ElfParser::Impl::readUint64(const uint8_t* data) const {
    if (elf_info_.data_encoding == ELFDATA2LSB) {
        return static_cast<uint64_t>(data[0]) |
               (static_cast<uint64_t>(data[1]) << 8) |
               (static_cast<uint64_t>(data[2]) << 16) |
               (static_cast<uint64_t>(data[3]) << 24) |
               (static_cast<uint64_t>(data[4]) << 32) |
               (static_cast<uint64_t>(data[5]) << 40) |
               (static_cast<uint64_t>(data[6]) << 48) |
               (static_cast<uint64_t>(data[7]) << 56);
    } else {
        return (static_cast<uint64_t>(data[0]) << 56) |
               (static_cast<uint64_t>(data[1]) << 48) |
               (static_cast<uint64_t>(data[2]) << 40) |
               (static_cast<uint64_t>(data[3]) << 32) |
               (static_cast<uint64_t>(data[4]) << 24) |
               (static_cast<uint64_t>(data[5]) << 16) |
               (static_cast<uint64_t>(data[6]) << 8) |
               static_cast<uint64_t>(data[7]);
    }
}

std::string ElfParser::Impl::getSectionTypeName(uint32_t type) const {
    switch (type) {
        case SHT_NULL: return "NULL";
        case SHT_PROGBITS: return "PROGBITS";
        case SHT_SYMTAB: return "SYMTAB";
        case SHT_STRTAB: return "STRTAB";
        case SHT_RELA: return "RELA";
        case SHT_HASH: return "HASH";
        case SHT_DYNAMIC: return "DYNAMIC";
        case SHT_NOTE: return "NOTE";
        case SHT_NOBITS: return "NOBITS";
        case SHT_REL: return "REL";
        case SHT_DYNSYM: return "DYNSYM";
        default: return "UNKNOWN(" + std::to_string(type) + ")";
    }
}

std::string ElfParser::Impl::getSegmentTypeName(uint32_t type) const {
    switch (type) {
        case PT_NULL: return "NULL";
        case PT_LOAD: return "LOAD";
        case PT_DYNAMIC: return "DYNAMIC";
        case PT_INTERP: return "INTERP";
        case PT_NOTE: return "NOTE";
        case PT_SHLIB: return "SHLIB";
        case PT_PHDR: return "PHDR";
        default: return "UNKNOWN(" + std::to_string(type) + ")";
    }
}

std::string ElfParser::Impl::getSymbolTypeName(uint8_t type) const {
    switch (type) {
        case STT_NOTYPE: return "NOTYPE";
        case STT_OBJECT: return "OBJECT";
        case STT_FUNC: return "FUNC";
        case STT_SECTION: return "SECTION";
        case STT_FILE: return "FILE";
        default: return "UNKNOWN(" + std::to_string(type) + ")";
    }
}

std::string ElfParser::Impl::getSymbolBindName(uint8_t bind) const {
    switch (bind) {
        case STB_LOCAL: return "LOCAL";
        case STB_GLOBAL: return "GLOBAL";
        case STB_WEAK: return "WEAK";
        default: return "UNKNOWN(" + std::to_string(bind) + ")";
    }
}

std::string ElfParser::Impl::getRelocationTypeName(uint32_t type) const {
    if (isRiscV()) {
        switch (type) {
            case R_RISCV_NONE: return "R_RISCV_NONE";
            case R_RISCV_32: return "R_RISCV_32";
            case R_RISCV_64: return "R_RISCV_64";
            case R_RISCV_BRANCH: return "R_RISCV_BRANCH";
            case R_RISCV_JAL: return "R_RISCV_JAL";
            case R_RISCV_CALL: return "R_RISCV_CALL";
            case R_RISCV_CALL_PLT: return "R_RISCV_CALL_PLT";
            case R_RISCV_GOT_HI20: return "R_RISCV_GOT_HI20";
            case R_RISCV_PCREL_HI20: return "R_RISCV_PCREL_HI20";
            case R_RISCV_PCREL_LO12_I: return "R_RISCV_PCREL_LO12_I";
            case R_RISCV_PCREL_LO12_S: return "R_RISCV_PCREL_LO12_S";
            case R_RISCV_HI20: return "R_RISCV_HI20";
            case R_RISCV_LO12_I: return "R_RISCV_LO12_I";
            case R_RISCV_LO12_S: return "R_RISCV_LO12_S";
            default: return "R_RISCV_UNKNOWN(" + std::to_string(type) + ")";
        }
    } else if (isX86_64()) {
        switch (type) {
            case R_X86_64_NONE: return "R_X86_64_NONE";
            case R_X86_64_64: return "R_X86_64_64";
            case R_X86_64_PC32: return "R_X86_64_PC32";
            case R_X86_64_32: return "R_X86_64_32";
            case R_X86_64_32S: return "R_X86_64_32S";
            case R_X86_64_PC64: return "R_X86_64_PC64";
            case R_X86_64_PC8: return "R_X86_64_PC8";
            default: return "R_X86_64_UNKNOWN(" + std::to_string(type) + ")";
        }
    }
    return "UNKNOWN(" + std::to_string(type) + ")";
}

void ElfParser::Impl::printHeader() const {
    std::cout << "ELF Header:\n";
    std::cout << "  Class: " << (is64Bit() ? "ELF64" : "ELF32") << "\n";
    std::cout << "  Data: " << (elf_info_.data_encoding == ELFDATA2LSB ? "Little Endian" : "Big Endian") << "\n";
    
    std::string type_str;
    switch (elf_info_.type) {
        case ET_NONE: type_str = "NONE"; break;
        case ET_REL: type_str = "REL (Relocatable)"; break;
        case ET_EXEC: type_str = "EXEC (Executable)"; break;
        case ET_DYN: type_str = "DYN (Shared Object)"; break;
        case ET_CORE: type_str = "CORE"; break;
        default: type_str = "UNKNOWN"; break;
    }
    std::cout << "  Type: " << type_str << "\n";
    
    std::string machine_str;
    switch (elf_info_.machine) {
        case EM_NONE: machine_str = "None"; break;
        case EM_386: machine_str = "Intel 80386"; break;
        case EM_X86_64: machine_str = "AMD x86-64"; break;
        case EM_RISCV: machine_str = "RISC-V"; break;
        default: machine_str = "Unknown (" + std::to_string(elf_info_.machine) + ")"; break;
    }
    std::cout << "  Machine: " << machine_str << "\n";
    std::cout << "  Entry: 0x" << std::hex << elf_info_.entry << std::dec << "\n";
    std::cout << "  Flags: 0x" << std::hex << elf_info_.flags << std::dec << "\n";
}

void ElfParser::Impl::printSections() const {
    std::cout << "\nSection Headers:\n";
    std::cout << "  [Nr] Name              Type            Address          Offset    Size\n";
    
    for (const auto& section : sections_) {
        std::cout << "  [" << std::setw(2) << section.index << "] "
                  << std::left << std::setw(18) << section.name
                  << std::left << std::setw(16) << getSectionTypeName(section.type)
                  << std::hex << std::setfill('0') << std::setw(16) << section.addr
                  << " " << std::setw(8) << section.offset
                  << " " << std::setw(8) << section.size
                  << std::dec << std::setfill(' ') << "\n";
    }
}

void ElfParser::Impl::printSegments() const {
    std::cout << "\nProgram Headers:\n";
    std::cout << "  Type    Offset    VirtAddr   PhysAddr   FileSz     MemSz      Flags\n";
    
    for (const auto& segment : segments_) {
        std::cout << "  " << std::left << std::setw(8) << getSegmentTypeName(segment.type)
                  << std::hex << std::setfill('0') << std::setw(8) << segment.offset
                  << "  " << std::setw(10) << segment.vaddr
                  << "  " << std::setw(10) << segment.paddr
                  << "  " << std::setw(10) << segment.filesz
                  << "  " << std::setw(10) << segment.memsz
                  << std::dec << std::setfill(' ') << "  0x" << std::hex << segment.flags << std::dec << "\n";
    }
}

void ElfParser::Impl::printSymbols() const {
    std::cout << "\nSymbol Table:\n";
    std::cout << "  Num  Value          Size  Type    Bind    Name\n";
    
    for (const auto& symbol : symbols_) {
        std::cout << "  " << std::setw(3) << symbol.index
                  << "  " << std::hex << std::setfill('0') << std::setw(14) << symbol.value
                  << std::dec << std::setfill(' ')
                  << "  " << std::setw(5) << symbol.size
                  << "  " << std::setw(7) << getSymbolTypeName(symbol.type)
                  << "  " << std::setw(7) << getSymbolBindName(symbol.bind)
                  << "  " << symbol.name << "\n";
    }
}

void ElfParser::Impl::printRelocations() const {
    std::cout << "\nRelocations:\n";
    std::cout << "  Offset          Type                      Symbol\n";
    
    for (const auto& reloc : relocations_) {
        std::cout << "  " << std::hex << std::setfill('0') << std::setw(16) << reloc.offset
                  << std::dec << std::setfill(' ')
                  << "  " << std::setw(24) << getRelocationTypeName(reloc.type)
                  << "  " << reloc.symbol_name;
        if (reloc.addend != 0) {
            std::cout << " + " << reloc.addend;
        }
        std::cout << "\n";
    }
}

}

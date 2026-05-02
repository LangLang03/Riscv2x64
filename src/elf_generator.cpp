#include "elf_generator.h"
#include <fstream>
#include <cstring>
#include <algorithm>
#include <map>

namespace riscv_to_x64 {

#define PF_X 0x1
#define PF_W 0x2
#define PF_R 0x4

#define PT_LOAD 1

#define ELF64_R_INFO(sym, type) (((sym) << 32) | (type))

class ElfGenerator::Impl {
public:
    uint64_t entry_point = 0x400000;
    uint64_t virtual_base = 0x400000;
    std::vector<GeneratedSection> sections;
    std::vector<GeneratedSymbol> symbols;
    std::map<std::string, uint32_t> symbol_name_to_index;
    std::string last_error;

    std::vector<uint8_t> buildStringTable(const std::vector<std::string>& strings);
    std::vector<uint8_t> buildSymbolTable(std::vector<uint8_t>& strtab);
    std::vector<uint8_t> buildSectionHeaderStringTable();
    std::vector<uint8_t> buildRelocationSection(const std::string& section_name);
    
    void writeElfHeader(std::vector<uint8_t>& buffer, uint16_t type,
                        uint64_t phoff, uint64_t shoff,
                        uint16_t phnum, uint16_t shnum, uint16_t shstrndx);
    void writeProgramHeaders(std::vector<uint8_t>& buffer);
    void writeSectionHeaders(std::vector<uint8_t>& buffer, 
                             const std::vector<uint8_t>& shstrtab,
                             uint64_t shoff);
    void writeSectionData(std::vector<uint8_t>& buffer);
    
    uint64_t alignUp(uint64_t value, uint64_t alignment);
    uint16_t findSectionIndex(const std::string& name);
};

ElfGenerator::ElfGenerator() : pImpl(std::make_unique<Impl>()) {}

ElfGenerator::~ElfGenerator() = default;

void ElfGenerator::setEntryPoint(uint64_t entry) {
    pImpl->entry_point = entry;
}

void ElfGenerator::setVirtualBaseAddress(uint64_t base_addr) {
    pImpl->virtual_base = base_addr;
}

void ElfGenerator::addSection(const std::string& name, uint32_t type, 
                              uint64_t flags, const uint8_t* data, 
                              size_t size, uint64_t addr, uint64_t addralign) {
    GeneratedSection section;
    section.name = name;
    section.type = type;
    section.flags = flags;
    section.addr = addr;
    section.addralign = addralign;
    
    if (data && size > 0) {
        section.data.assign(data, data + size);
    }
    
    pImpl->sections.push_back(std::move(section));
}

void ElfGenerator::addTextSection(const uint8_t* code, size_t size, uint64_t addr) {
    uint64_t actual_addr = addr ? addr : pImpl->virtual_base + 0x1000;
    addSection(".text", SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, 
               code, size, actual_addr, 16);
}

void ElfGenerator::addDataSection(const uint8_t* data, size_t size, uint64_t addr) {
    uint64_t actual_addr = addr ? addr : pImpl->virtual_base + 0x2000;
    addSection(".data", SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 
               data, size, actual_addr, 16);
}

void ElfGenerator::addBssSection(size_t size, uint64_t addr) {
    uint64_t actual_addr = addr ? addr : pImpl->virtual_base + 0x3000;
    GeneratedSection section;
    section.name = ".bss";
    section.type = SHT_NOBITS;
    section.flags = SHF_ALLOC | SHF_WRITE;
    section.addr = actual_addr;
    section.addralign = 16;
    section.data.resize(size);
    pImpl->sections.push_back(std::move(section));
}

void ElfGenerator::addRodataSection(const uint8_t* data, size_t size, uint64_t addr) {
    uint64_t actual_addr = addr ? addr : pImpl->virtual_base + 0x4000;
    addSection(".rodata", SHT_PROGBITS, SHF_ALLOC, 
               data, size, actual_addr, 16);
}

void ElfGenerator::addSymbol(const std::string& name, uint64_t value, 
                             uint64_t size, uint8_t type, uint8_t bind, 
                             uint16_t shndx) {
    GeneratedSymbol symbol;
    symbol.name = name;
    symbol.value = value;
    symbol.size = size;
    symbol.type = type;
    symbol.bind = bind;
    symbol.shndx = shndx;
    
    uint32_t index = static_cast<uint32_t>(pImpl->symbols.size());
    pImpl->symbol_name_to_index[name] = index;
    pImpl->symbols.push_back(std::move(symbol));
}

void ElfGenerator::addRelocation(const std::string& section_name, uint64_t offset,
                                 uint32_t type, uint32_t symbol_index, 
                                 int64_t addend) {
    GeneratedRelocation reloc;
    reloc.offset = offset;
    reloc.type = type;
    reloc.symbol_index = symbol_index;
    reloc.addend = addend;
    reloc.section_name = section_name;
    
    for (auto& section : pImpl->sections) {
        if (section.name == section_name) {
            section.relocations.push_back(std::move(reloc));
            return;
        }
    }
    
    pImpl->last_error = "Section not found: " + section_name;
}

void ElfGenerator::addRelocationForSymbol(const std::string& section_name, 
                                          uint64_t offset, uint32_t type,
                                          const std::string& symbol_name, 
                                          int64_t addend) {
    auto it = pImpl->symbol_name_to_index.find(symbol_name);
    if (it != pImpl->symbol_name_to_index.end()) {
        addRelocation(section_name, offset, type, it->second, addend);
    } else {
        pImpl->last_error = "Symbol not found: " + symbol_name;
    }
}

uint64_t ElfGenerator::Impl::alignUp(uint64_t value, uint64_t alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

uint16_t ElfGenerator::Impl::findSectionIndex(const std::string& name) {
    for (size_t i = 0; i < sections.size(); ++i) {
        if (sections[i].name == name) {
            return static_cast<uint16_t>(i + 1);
        }
    }
    return 0;
}

std::vector<uint8_t> ElfGenerator::Impl::buildStringTable(const std::vector<std::string>& strings) {
    std::vector<uint8_t> strtab;
    strtab.push_back(0);
    
    for (const auto& str : strings) {
        for (char c : str) {
            strtab.push_back(static_cast<uint8_t>(c));
        }
        strtab.push_back(0);
    }
    
    return strtab;
}

std::vector<uint8_t> ElfGenerator::Impl::buildSymbolTable(std::vector<uint8_t>& strtab) {
    std::vector<uint8_t> symtab;
    
    Elf64_Sym null_sym = {};
    uint8_t* null_ptr = reinterpret_cast<uint8_t*>(&null_sym);
    for (size_t i = 0; i < sizeof(Elf64_Sym); ++i) {
        symtab.push_back(null_ptr[i]);
    }
    
    for (const auto& sym : symbols) {
        Elf64_Sym elf_sym;
        
        uint32_t name_offset = 0;
        for (size_t i = 1; i < strtab.size(); ++i) {
            if (strcmp(reinterpret_cast<const char*>(&strtab[i]), sym.name.c_str()) == 0) {
                name_offset = static_cast<uint32_t>(i);
                break;
            }
        }
        
        if (name_offset == 0) {
            name_offset = static_cast<uint32_t>(strtab.size());
            for (char c : sym.name) {
                strtab.push_back(static_cast<uint8_t>(c));
            }
            strtab.push_back(0);
        }
        
        elf_sym.st_name = name_offset;
        elf_sym.st_info = (sym.bind << 4) | sym.type;
        elf_sym.st_other = 0;
        elf_sym.st_shndx = sym.shndx;
        elf_sym.st_value = sym.value;
        elf_sym.st_size = sym.size;
        
        uint8_t* sym_ptr = reinterpret_cast<uint8_t*>(&elf_sym);
        for (size_t i = 0; i < sizeof(Elf64_Sym); ++i) {
            symtab.push_back(sym_ptr[i]);
        }
    }
    
    return symtab;
}

std::vector<uint8_t> ElfGenerator::Impl::buildSectionHeaderStringTable() {
    std::vector<uint8_t> shstrtab;
    shstrtab.push_back(0);
    
    for (const auto& section : sections) {
        for (char c : section.name) {
            shstrtab.push_back(static_cast<uint8_t>(c));
        }
        shstrtab.push_back(0);
    }
    
    return shstrtab;
}

std::vector<uint8_t> ElfGenerator::Impl::buildRelocationSection(const std::string& section_name) {
    std::vector<uint8_t> rela_data;
    
    for (const auto& section : sections) {
        if (section.name == section_name) {
            for (const auto& reloc : section.relocations) {
                Elf64_Rela rela;
                rela.r_offset = reloc.offset;
                rela.r_info = ELF64_R_INFO(static_cast<uint64_t>(reloc.symbol_index), reloc.type);
                rela.r_addend = reloc.addend;
                
                uint8_t* rela_ptr = reinterpret_cast<uint8_t*>(&rela);
                for (size_t i = 0; i < sizeof(Elf64_Rela); ++i) {
                    rela_data.push_back(rela_ptr[i]);
                }
            }
            break;
        }
    }
    
    return rela_data;
}

void ElfGenerator::Impl::writeElfHeader(std::vector<uint8_t>& buffer, 
                                        uint16_t type, uint64_t phoff,
                                        uint64_t shoff, uint16_t phnum,
                                        uint16_t shnum, uint16_t shstrndx) {
    Elf64_Ehdr ehdr = {};
    
    ehdr.e_ident[0] = ELFMAG0;
    ehdr.e_ident[1] = ELFMAG1;
    ehdr.e_ident[2] = ELFMAG2;
    ehdr.e_ident[3] = ELFMAG3;
    ehdr.e_ident[4] = ELFCLASS64;
    ehdr.e_ident[5] = ELFDATA2LSB;
    ehdr.e_ident[6] = 1;
    ehdr.e_ident[7] = 0;
    for (int i = 8; i < EI_NIDENT; ++i) {
        ehdr.e_ident[i] = 0;
    }
    
    ehdr.e_type = type;
    ehdr.e_machine = EM_X86_64;
    ehdr.e_version = 1;
    ehdr.e_entry = entry_point;
    ehdr.e_phoff = phoff;
    ehdr.e_shoff = shoff;
    ehdr.e_flags = 0;
    ehdr.e_ehsize = sizeof(Elf64_Ehdr);
    ehdr.e_phentsize = sizeof(Elf64_Phdr);
    ehdr.e_phnum = phnum;
    ehdr.e_shentsize = sizeof(Elf64_Shdr);
    ehdr.e_shnum = shnum;
    ehdr.e_shstrndx = shstrndx;
    
    uint8_t* ehdr_ptr = reinterpret_cast<uint8_t*>(&ehdr);
    buffer.insert(buffer.end(), ehdr_ptr, ehdr_ptr + sizeof(Elf64_Ehdr));
}

void ElfGenerator::Impl::writeProgramHeaders(std::vector<uint8_t>& buffer) {
    size_t current_offset = sizeof(Elf64_Ehdr);
    uint16_t phnum = 0;
    for (const auto& section : sections) {
        if (section.flags & SHF_ALLOC) {
            phnum++;
        }
    }
    current_offset += (phnum + 1) * sizeof(Elf64_Phdr);  // +1 for GNU_STACK
    
    std::vector<size_t> section_file_offsets(sections.size());
    for (size_t i = 0; i < sections.size(); ++i) {
        const auto& section = sections[i];
        if (section.type != SHT_NOBITS && (section.flags & SHF_ALLOC)) {
            section_file_offsets[i] = current_offset;
            current_offset = alignUp(current_offset + section.data.size(), 16);
        }
    }
    
    for (size_t i = 0; i < sections.size(); ++i) {
        const auto& section = sections[i];
        if (section.flags & SHF_ALLOC) {
            Elf64_Phdr phdr = {};
            phdr.p_type = PT_LOAD;
            
            if (section.flags & SHF_EXECINSTR) {
                phdr.p_flags = PF_R | PF_X;
            } else if (section.flags & SHF_WRITE) {
                phdr.p_flags = PF_R | PF_W;
            } else {
                phdr.p_flags = PF_R;
            }
            
            if (section.type == SHT_NOBITS) {
                phdr.p_offset = 0;
                phdr.p_filesz = 0;
                phdr.p_memsz = section.data.size();
            } else {
                phdr.p_offset = section_file_offsets[i];
                phdr.p_filesz = section.data.size();
                phdr.p_memsz = section.data.size();
            }
            
            phdr.p_vaddr = section.addr;
            phdr.p_paddr = section.addr;
            phdr.p_align = section.addralign;
            
            uint8_t* phdr_ptr = reinterpret_cast<uint8_t*>(&phdr);
            buffer.insert(buffer.end(), phdr_ptr, phdr_ptr + sizeof(Elf64_Phdr));
        }
    }
    
    Elf64_Phdr stack_phdr = {};
    stack_phdr.p_type = PT_GNU_STACK;
    stack_phdr.p_flags = PF_R | PF_W;
    stack_phdr.p_offset = 0;
    stack_phdr.p_vaddr = 0;
    stack_phdr.p_paddr = 0;
    stack_phdr.p_filesz = 0;
    stack_phdr.p_memsz = 0;
    stack_phdr.p_align = 0x10;
    
    uint8_t* stack_phdr_ptr = reinterpret_cast<uint8_t*>(&stack_phdr);
    buffer.insert(buffer.end(), stack_phdr_ptr, stack_phdr_ptr + sizeof(Elf64_Phdr));
}

void ElfGenerator::Impl::writeSectionHeaders(std::vector<uint8_t>& buffer,
                                             const std::vector<uint8_t>& shstrtab,
                                             uint64_t) {
    Elf64_Shdr null_shdr = {};
    uint8_t* null_ptr = reinterpret_cast<uint8_t*>(&null_shdr);
    buffer.insert(buffer.end(), null_ptr, null_ptr + sizeof(Elf64_Shdr));
    
    size_t current_offset = sizeof(Elf64_Ehdr);
    uint16_t phnum = 0;
    for (const auto& section : sections) {
        if (section.flags & SHF_ALLOC) {
            phnum++;
        }
    }
    current_offset += (phnum + 1) * sizeof(Elf64_Phdr);
    
    std::vector<size_t> section_offsets(sections.size());
    for (size_t i = 0; i < sections.size(); ++i) {
        const auto& section = sections[i];
        if (section.type != SHT_NOBITS) {
            section_offsets[i] = current_offset;
            current_offset = alignUp(current_offset + section.data.size(), 16);
        }
    }
    
    for (size_t i = 0; i < sections.size(); ++i) {
        const auto& section = sections[i];
        Elf64_Shdr shdr = {};
        
        uint32_t name_offset = 0;
        for (size_t j = 1; j < shstrtab.size(); ++j) {
            bool match = true;
            for (size_t k = 0; k < section.name.size(); ++k) {
                if (shstrtab[j + k] != section.name[k]) {
                    match = false;
                    break;
                }
            }
            if (match && shstrtab[j + section.name.size()] == 0) {
                name_offset = static_cast<uint32_t>(j);
                break;
            }
        }
        
        shdr.sh_name = name_offset;
        
        shdr.sh_type = section.type;
        shdr.sh_flags = section.flags;
        shdr.sh_addr = section.addr;
        
        if (section.type == SHT_NOBITS) {
            shdr.sh_offset = 0;
            shdr.sh_size = section.data.size();
        } else {
            shdr.sh_offset = section_offsets[i];
            shdr.sh_size = section.data.size();
        }
        
        shdr.sh_link = 0;
        shdr.sh_info = 0;
        shdr.sh_addralign = section.addralign;
        shdr.sh_entsize = 0;
        
        uint8_t* shdr_ptr = reinterpret_cast<uint8_t*>(&shdr);
        buffer.insert(buffer.end(), shdr_ptr, shdr_ptr + sizeof(Elf64_Shdr));
    }
}

void ElfGenerator::Impl::writeSectionData(std::vector<uint8_t>& buffer) {
    for (const auto& section : sections) {
        if (section.type != SHT_NOBITS) {
            buffer.insert(buffer.end(), section.data.begin(), section.data.end());
        }
    }
}

std::vector<uint8_t> ElfGenerator::getExecutableBuffer() {
    std::vector<uint8_t> buffer;
    
    const uint64_t PAGE_SIZE = 0x1000;
    
    uint16_t phnum = 0;
    for (const auto& section : pImpl->sections) {
        if (section.flags & SHF_ALLOC) {
            phnum++;
        }
    }
    phnum++;  // For GNU_STACK
    
    std::vector<uint8_t> shstrtab_data;
    shstrtab_data.push_back(0);
    
    for (const auto& section : pImpl->sections) {
        for (char c : section.name) {
            shstrtab_data.push_back(static_cast<uint8_t>(c));
        }
        shstrtab_data.push_back(0);
    }
    
    uint32_t shstrtab_name_offset = static_cast<uint32_t>(shstrtab_data.size());
    const char* shstrtab_name = ".shstrtab";
    for (const char* p = shstrtab_name; *p; ++p) {
        shstrtab_data.push_back(static_cast<uint8_t>(*p));
    }
    shstrtab_data.push_back(0);
    
    uint64_t phoff = sizeof(Elf64_Ehdr);
    uint64_t shoff = 0;
    uint16_t shnum = pImpl->sections.size() + 2;
    uint16_t shstrndx = shnum - 1;
    
    pImpl->writeElfHeader(buffer, ET_EXEC, phoff, shoff, phnum, shnum, shstrndx);
    
    std::vector<size_t> section_file_offsets(pImpl->sections.size());
    std::vector<uint64_t> section_virtual_addrs(pImpl->sections.size());
    
    size_t current_file_offset = PAGE_SIZE;
    
    for (size_t i = 0; i < pImpl->sections.size(); ++i) {
        const auto& section = pImpl->sections[i];
        if (section.flags & SHF_ALLOC && section.type != SHT_NOBITS) {
            section_virtual_addrs[i] = section.addr;
            section_file_offsets[i] = current_file_offset;
            
            current_file_offset = pImpl->alignUp(current_file_offset + section.data.size(), PAGE_SIZE);
        }
    }
    
    for (size_t i = 0; i < pImpl->sections.size(); ++i) {
        const auto& section = pImpl->sections[i];
        if (section.flags & SHF_ALLOC) {
            Elf64_Phdr phdr = {};
            phdr.p_type = PT_LOAD;
            
            if (section.flags & SHF_EXECINSTR) {
                phdr.p_flags = PF_R | PF_X;
            } else if (section.flags & SHF_WRITE) {
                phdr.p_flags = PF_R | PF_W;
            } else {
                phdr.p_flags = PF_R;
            }
            
            if (section.type == SHT_NOBITS) {
                phdr.p_offset = 0;
                phdr.p_filesz = 0;
                phdr.p_memsz = section.data.size();
                phdr.p_vaddr = section.addr;
                phdr.p_paddr = section.addr;
            } else {
                phdr.p_offset = section_file_offsets[i];
                phdr.p_filesz = section.data.size();
                phdr.p_memsz = section.data.size();
                phdr.p_vaddr = section_virtual_addrs[i];
                phdr.p_paddr = section_virtual_addrs[i];
            }
            
            phdr.p_align = PAGE_SIZE;
            
            uint8_t* phdr_ptr = reinterpret_cast<uint8_t*>(&phdr);
            buffer.insert(buffer.end(), phdr_ptr, phdr_ptr + sizeof(Elf64_Phdr));
        }
    }
    
    Elf64_Phdr stack_phdr = {};
    stack_phdr.p_type = PT_GNU_STACK;
    stack_phdr.p_flags = PF_R | PF_W;
    stack_phdr.p_offset = 0;
    stack_phdr.p_vaddr = 0;
    stack_phdr.p_paddr = 0;
    stack_phdr.p_filesz = 0;
    stack_phdr.p_memsz = 0;
    stack_phdr.p_align = PAGE_SIZE;
    
    uint8_t* stack_phdr_ptr = reinterpret_cast<uint8_t*>(&stack_phdr);
    buffer.insert(buffer.end(), stack_phdr_ptr, stack_phdr_ptr + sizeof(Elf64_Phdr));
    
    while (buffer.size() < PAGE_SIZE) {
        buffer.push_back(0);
    }
    
    for (size_t i = 0; i < pImpl->sections.size(); ++i) {
        const auto& section = pImpl->sections[i];
        if (section.flags & SHF_ALLOC && section.type != SHT_NOBITS) {
            size_t target_offset = section_file_offsets[i];
            while (buffer.size() < target_offset) {
                buffer.push_back(0);
            }
            buffer.insert(buffer.end(), section.data.begin(), section.data.end());
        }
    }
    
    size_t shstrtab_offset = buffer.size();
    buffer.insert(buffer.end(), shstrtab_data.begin(), shstrtab_data.end());
    
    shoff = buffer.size();
    
    Elf64_Shdr null_shdr = {};
    uint8_t* null_ptr = reinterpret_cast<uint8_t*>(&null_shdr);
    buffer.insert(buffer.end(), null_ptr, null_ptr + sizeof(Elf64_Shdr));
    
    for (size_t i = 0; i < pImpl->sections.size(); ++i) {
        const auto& section = pImpl->sections[i];
        Elf64_Shdr shdr = {};
        
        uint32_t name_offset = 0;
        for (size_t j = 1; j < shstrtab_data.size(); ++j) {
            bool match = true;
            for (size_t k = 0; k < section.name.size(); ++k) {
                if (shstrtab_data[j + k] != section.name[k]) {
                    match = false;
                    break;
                }
            }
            if (match && shstrtab_data[j + section.name.size()] == 0) {
                name_offset = static_cast<uint32_t>(j);
                break;
            }
        }
        
        shdr.sh_name = name_offset;
        shdr.sh_type = section.type;
        shdr.sh_flags = section.flags;
        
        if (section.type == SHT_NOBITS) {
            shdr.sh_offset = 0;
            shdr.sh_size = section.data.size();
            shdr.sh_addr = 0;
        } else if (section.flags & SHF_ALLOC) {
            shdr.sh_offset = section_file_offsets[i];
            shdr.sh_size = section.data.size();
            shdr.sh_addr = section_virtual_addrs[i];
        } else {
            shdr.sh_offset = 0;
            shdr.sh_size = section.data.size();
            shdr.sh_addr = 0;
        }
        
        shdr.sh_link = 0;
        shdr.sh_info = 0;
        shdr.sh_addralign = section.addralign;
        shdr.sh_entsize = 0;
        
        uint8_t* shdr_ptr = reinterpret_cast<uint8_t*>(&shdr);
        buffer.insert(buffer.end(), shdr_ptr, shdr_ptr + sizeof(Elf64_Shdr));
    }
    
    Elf64_Shdr shstrtab_shdr = {};
    shstrtab_shdr.sh_name = shstrtab_name_offset;
    shstrtab_shdr.sh_type = SHT_STRTAB;
    shstrtab_shdr.sh_offset = shstrtab_offset;
    shstrtab_shdr.sh_size = shstrtab_data.size();
    shstrtab_shdr.sh_addralign = 1;
    
    uint8_t* shstrtab_shdr_ptr = reinterpret_cast<uint8_t*>(&shstrtab_shdr);
    buffer.insert(buffer.end(), shstrtab_shdr_ptr, shstrtab_shdr_ptr + sizeof(Elf64_Shdr));
    
    uint8_t* entry_ptr = reinterpret_cast<uint8_t*>(&pImpl->entry_point);
    for (size_t i = 0; i < sizeof(uint64_t); ++i) {
        buffer[24 + i] = entry_ptr[i];
    }
    
    uint8_t* shoff_ptr = reinterpret_cast<uint8_t*>(&shoff);
    for (size_t i = 0; i < sizeof(uint64_t); ++i) {
        buffer[40 + i] = shoff_ptr[i];
    }
    
    return buffer;
}

std::vector<uint8_t> ElfGenerator::getObjectFileBuffer() {
    std::vector<uint8_t> buffer;
    
    uint16_t shnum = pImpl->sections.size() + 3;
    uint16_t shstrndx = shnum - 1;
    
    pImpl->writeElfHeader(buffer, ET_REL, 0, 0, 0, shnum, shstrndx);
    
    for (const auto& section : pImpl->sections) {
        if (section.type != SHT_NOBITS) {
            size_t aligned_offset = pImpl->alignUp(buffer.size(), section.addralign);
            while (buffer.size() < aligned_offset) {
                buffer.push_back(0);
            }
            buffer.insert(buffer.end(), section.data.begin(), section.data.end());
        }
    }
    
    std::vector<uint8_t> strtab_data;
    strtab_data.push_back(0);
    for (const auto& sym : pImpl->symbols) {
        for (char c : sym.name) {
            strtab_data.push_back(static_cast<uint8_t>(c));
        }
        strtab_data.push_back(0);
    }
    
    size_t strtab_offset = buffer.size();
    buffer.insert(buffer.end(), strtab_data.begin(), strtab_data.end());
    
    std::vector<uint8_t> symtab_data;
    Elf64_Sym null_sym = {};
    uint8_t* null_sym_ptr = reinterpret_cast<uint8_t*>(&null_sym);
    for (size_t i = 0; i < sizeof(Elf64_Sym); ++i) {
        symtab_data.push_back(null_sym_ptr[i]);
    }
    
    for (const auto& sym : pImpl->symbols) {
        Elf64_Sym elf_sym;
        elf_sym.st_name = 0;
        for (size_t i = 1; i < strtab_data.size(); ++i) {
            bool match = true;
            for (size_t j = 0; j < sym.name.size(); ++j) {
                if (strtab_data[i + j] != sym.name[j]) {
                    match = false;
                    break;
                }
            }
            if (match && strtab_data[i + sym.name.size()] == 0) {
                elf_sym.st_name = static_cast<uint32_t>(i);
                break;
            }
        }
        
        elf_sym.st_info = (sym.bind << 4) | sym.type;
        elf_sym.st_other = 0;
        elf_sym.st_shndx = sym.shndx;
        elf_sym.st_value = sym.value;
        elf_sym.st_size = sym.size;
        
        uint8_t* sym_ptr = reinterpret_cast<uint8_t*>(&elf_sym);
        for (size_t i = 0; i < sizeof(Elf64_Sym); ++i) {
            symtab_data.push_back(sym_ptr[i]);
        }
    }
    
    size_t symtab_offset = buffer.size();
    buffer.insert(buffer.end(), symtab_data.begin(), symtab_data.end());
    
    std::vector<uint8_t> shstrtab = pImpl->buildSectionHeaderStringTable();
    size_t shstrtab_offset = buffer.size();
    buffer.insert(buffer.end(), shstrtab.begin(), shstrtab.end());
    
    uint64_t shoff = buffer.size();
    
    Elf64_Shdr null_shdr = {};
    uint8_t* null_ptr = reinterpret_cast<uint8_t*>(&null_shdr);
    buffer.insert(buffer.end(), null_ptr, null_ptr + sizeof(Elf64_Shdr));
    
    size_t current_offset = sizeof(Elf64_Ehdr);
    std::map<std::string, size_t> section_offsets;
    for (const auto& section : pImpl->sections) {
        if (section.type != SHT_NOBITS) {
            section_offsets[section.name] = current_offset;
            current_offset = pImpl->alignUp(current_offset + section.data.size(), 16);
        }
    }
    
    size_t name_offset = 1;
    for (const auto& section : pImpl->sections) {
        Elf64_Shdr shdr = {};
        
        shdr.sh_name = static_cast<uint32_t>(name_offset);
        name_offset += section.name.size() + 1;
        
        shdr.sh_type = section.type;
        shdr.sh_flags = section.flags;
        shdr.sh_addr = section.addr;
        
        if (section.type == SHT_NOBITS) {
            shdr.sh_offset = 0;
            shdr.sh_size = section.data.size();
        } else {
            shdr.sh_offset = section_offsets[section.name];
            shdr.sh_size = section.data.size();
        }
        
        shdr.sh_link = 0;
        shdr.sh_info = 0;
        shdr.sh_addralign = section.addralign;
        shdr.sh_entsize = 0;
        
        uint8_t* shdr_ptr = reinterpret_cast<uint8_t*>(&shdr);
        buffer.insert(buffer.end(), shdr_ptr, shdr_ptr + sizeof(Elf64_Shdr));
    }
    
    Elf64_Shdr strtab_shdr = {};
    strtab_shdr.sh_name = static_cast<uint32_t>(name_offset);
    name_offset += 8;
    strtab_shdr.sh_type = SHT_STRTAB;
    strtab_shdr.sh_offset = strtab_offset;
    strtab_shdr.sh_size = strtab_data.size();
    strtab_shdr.sh_addralign = 1;
    
    uint8_t* strtab_shdr_ptr = reinterpret_cast<uint8_t*>(&strtab_shdr);
    buffer.insert(buffer.end(), strtab_shdr_ptr, strtab_shdr_ptr + sizeof(Elf64_Shdr));
    
    Elf64_Shdr symtab_shdr = {};
    symtab_shdr.sh_name = static_cast<uint32_t>(name_offset);
    name_offset += 8;
    symtab_shdr.sh_type = SHT_SYMTAB;
    symtab_shdr.sh_offset = symtab_offset;
    symtab_shdr.sh_size = symtab_data.size();
    symtab_shdr.sh_link = pImpl->sections.size() + 1;
    symtab_shdr.sh_info = 1;
    symtab_shdr.sh_addralign = 8;
    symtab_shdr.sh_entsize = sizeof(Elf64_Sym);
    
    uint8_t* symtab_shdr_ptr = reinterpret_cast<uint8_t*>(&symtab_shdr);
    buffer.insert(buffer.end(), symtab_shdr_ptr, symtab_shdr_ptr + sizeof(Elf64_Shdr));
    
    Elf64_Shdr shstrtab_shdr = {};
    shstrtab_shdr.sh_name = static_cast<uint32_t>(name_offset);
    shstrtab_shdr.sh_type = SHT_STRTAB;
    shstrtab_shdr.sh_offset = shstrtab_offset;
    shstrtab_shdr.sh_size = shstrtab.size();
    shstrtab_shdr.sh_addralign = 1;
    
    uint8_t* shstrtab_shdr_ptr = reinterpret_cast<uint8_t*>(&shstrtab_shdr);
    buffer.insert(buffer.end(), shstrtab_shdr_ptr, shstrtab_shdr_ptr + sizeof(Elf64_Shdr));
    
    uint8_t* shoff_ptr = reinterpret_cast<uint8_t*>(&shoff);
    for (size_t i = 0; i < sizeof(uint64_t); ++i) {
        buffer[40 + i] = shoff_ptr[i];
    }
    
    return buffer;
}

bool ElfGenerator::generateExecutable(const std::string& filename) {
    std::vector<uint8_t> buffer = getExecutableBuffer();
    return writeBufferToFile(filename, buffer);
}

bool ElfGenerator::generateObjectFile(const std::string& filename) {
    std::vector<uint8_t> buffer = getObjectFileBuffer();
    return writeBufferToFile(filename, buffer);
}

void ElfGenerator::clear() {
    pImpl->sections.clear();
    pImpl->symbols.clear();
    pImpl->symbol_name_to_index.clear();
    pImpl->last_error.clear();
}

std::string ElfGenerator::getLastError() const {
    return pImpl->last_error;
}

bool ElfGenerator::writeBufferToFile(const std::string& filename, 
                                      const std::vector<uint8_t>& buffer) {
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
    return file.good();
}

}

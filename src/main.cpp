#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <cstring>
#include <algorithm>
#include <sstream>

#include "elf_parser.h"
#include "riscv_decoder.h"
#include "x64_encoder.h"
#include "address_mapper.h"
#include "syscall_converter.h"
#include "elf_generator.h"

using namespace riscv_to_x64;

struct ConversionStats {
    uint64_t total_instructions = 0;
    uint64_t converted_instructions = 0;
    uint64_t failed_instructions = 0;
    uint64_t syscall_conversions = 0;
    uint64_t branch_instructions = 0;
    uint64_t total_riscv_bytes = 0;
    uint64_t total_x64_bytes = 0;
    double conversion_time_ms = 0.0;
    std::string error_message;
};

struct ProgramOptions {
    std::string input_file;
    std::string output_file;
    bool verbose = false;
    bool show_stats = true;
    bool generate_executable = true;
    uint64_t code_base_addr = 0x400000;
    uint64_t data_base_addr = 0x600000;
    bool print_help = false;
    bool print_version = false;
};

class Logger {
public:
    enum class Level {
        DEBUG,
        INFO,
        WARNING,
        ERROR
    };

    static void setLevel(Level level) {
        current_level = level;
    }

    static void debug(const std::string& msg) {
        if (current_level <= Level::DEBUG) {
            std::cout << "[DEBUG] " << msg << std::endl;
        }
    }

    static void info(const std::string& msg) {
        if (current_level <= Level::INFO) {
            std::cout << "[INFO] " << msg << std::endl;
        }
    }

    static void warning(const std::string& msg) {
        if (current_level <= Level::WARNING) {
            std::cerr << "[WARNING] " << msg << std::endl;
        }
    }

    static void error(const std::string& msg) {
        if (current_level <= Level::ERROR) {
            std::cerr << "[ERROR] " << msg << std::endl;
        }
    }

private:
    static Level current_level;
};

Logger::Level Logger::current_level = Logger::Level::INFO;

void printVersion() {
    std::cout << "RISC-V to X64 Converter v1.0.0" << std::endl;
    std::cout << "Copyright (C) 2024. Licensed under MIT License." << std::endl;
}

void printHelp(const char* program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS] <input_file> -o <output_file>" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h, --help              Show this help message" << std::endl;
    std::cout << "  -v, --version           Show version information" << std::endl;
    std::cout << "  -o, --output <file>     Output file path (required)" << std::endl;
    std::cout << "  --verbose               Enable verbose output" << std::endl;
    std::cout << "  --no-stats              Disable statistics output" << std::endl;
    std::cout << "  --object                Generate object file instead of executable" << std::endl;
    std::cout << "  --code-base <addr>      Set code base address (default: 0x400000)" << std::endl;
    std::cout << "  --data-base <addr>      Set data base address (default: 0x600000)" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  " << program_name << " input.elf -o output.elf" << std::endl;
    std::cout << "  " << program_name << " --verbose input.elf -o output.elf" << std::endl;
    std::cout << "  " << program_name << " --object input.o -o output.o" << std::endl;
}

bool parseCommandLine(int argc, char* argv[], ProgramOptions& options) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            options.print_help = true;
            return true;
        }
        else if (arg == "-v" || arg == "--version") {
            options.print_version = true;
            return true;
        }
        else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                options.output_file = argv[++i];
            } else {
                Logger::error("Option --output requires an argument");
                return false;
            }
        }
        else if (arg == "--verbose") {
            options.verbose = true;
            Logger::setLevel(Logger::Level::DEBUG);
        }
        else if (arg == "--no-stats") {
            options.show_stats = false;
        }
        else if (arg == "--object") {
            options.generate_executable = false;
        }
        else if (arg == "--code-base") {
            if (i + 1 < argc) {
                std::string addr_str = argv[++i];
                try {
                    if (addr_str.substr(0, 2) == "0x" || addr_str.substr(0, 2) == "0X") {
                        options.code_base_addr = std::stoull(addr_str, nullptr, 16);
                    } else {
                        options.code_base_addr = std::stoull(addr_str);
                    }
                } catch (...) {
                    Logger::error("Invalid code base address: " + addr_str);
                    return false;
                }
            } else {
                Logger::error("Option --code-base requires an argument");
                return false;
            }
        }
        else if (arg == "--data-base") {
            if (i + 1 < argc) {
                std::string addr_str = argv[++i];
                try {
                    if (addr_str.substr(0, 2) == "0x" || addr_str.substr(0, 2) == "0X") {
                        options.data_base_addr = std::stoull(addr_str, nullptr, 16);
                    } else {
                        options.data_base_addr = std::stoull(addr_str);
                    }
                } catch (...) {
                    Logger::error("Invalid data base address: " + addr_str);
                    return false;
                }
            } else {
                Logger::error("Option --data-base requires an argument");
                return false;
            }
        }
        else if (arg[0] != '-') {
            if (options.input_file.empty()) {
                options.input_file = arg;
            } else {
                Logger::error("Multiple input files specified");
                return false;
            }
        }
        else {
            Logger::error("Unknown option: " + arg);
            return false;
        }
    }

    if (!options.print_help && !options.print_version) {
        if (options.input_file.empty()) {
            Logger::error("No input file specified");
            return false;
        }
        if (options.output_file.empty()) {
            Logger::error("No output file specified (use -o option)");
            return false;
        }
    }

    return true;
}

bool validateInputFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        Logger::error("Cannot open input file: " + filename);
        return false;
    }
    
    file.seekg(0, std::ios::end);
    if (file.tellg() == 0) {
        Logger::error("Input file is empty: " + filename);
        return false;
    }
    
    return true;
}

struct InstructionMapping {
    size_t riscv_offset;
    size_t riscv_size;
    size_t x64_offset;
    size_t x64_size;
};

struct BranchFixup {
    size_t x64_source_offset;
    int64_t riscv_target_offset;
    bool is_call;
};

struct ConversionResult {
    std::vector<uint8_t> x64_code;
    std::vector<InstructionMapping> inst_mappings;
};

ConversionResult convertInstructions(const std::vector<uint8_t>& riscv_code,
                        ConversionStats& stats,
                        RiscvDecoder& decoder,
                        X64Encoder& encoder,
                        const AddressMapper& mapper,
                        uint64_t text_base_addr,
                        const std::vector<Section>& sections) {
    ConversionResult result;
    stats.total_riscv_bytes = riscv_code.size();
    stats.total_instructions = 0;

    std::vector<BranchFixup> branch_fixups;
    
    size_t x64_offset = 0;

    for (size_t i = 0; i < riscv_code.size(); ) {
        if (i + 2 > riscv_code.size()) {
            Logger::warning("Truncated instruction at end of code");
            break;
        }

        uint16_t inst16 = static_cast<uint16_t>(riscv_code[i]) |
                         (static_cast<uint16_t>(riscv_code[i + 1]) << 8);

        RiscvInstruction decoded;
        size_t inst_size;

        if (decoder.isCompressed(inst16)) {
            decoded = decoder.decodeCompressed(inst16);
            inst_size = 2;
            stats.total_instructions++;
        } else {
            if (i + 4 > riscv_code.size()) {
                Logger::warning("Truncated 32-bit instruction at offset " + std::to_string(i));
                break;
            }
            uint32_t inst32 = static_cast<uint32_t>(riscv_code[i]) |
                             (static_cast<uint32_t>(riscv_code[i + 1]) << 8) |
                             (static_cast<uint32_t>(riscv_code[i + 2]) << 16) |
                             (static_cast<uint32_t>(riscv_code[i + 3]) << 24);
            decoded = decoder.decode64(inst32);
            inst_size = 4;
            stats.total_instructions++;
        }

        if (!decoded.valid) {
            stats.failed_instructions++;
            Logger::warning("Invalid instruction at offset " + std::to_string(i));
            i += inst_size;
            continue;
        }

        Logger::debug("Decoded instruction: " + decoded.mnemonic + 
                     " (extension: " + std::to_string(static_cast<int>(decoded.extension)) + 
                     ", rd: " + std::to_string(decoded.rd) + ")");

        std::vector<X64Instruction> x64_insts;
        
        std::string mnemonic_lower = decoded.mnemonic;
        for (char& c : mnemonic_lower) {
            c = std::tolower(c);
        }
        
        if (mnemonic_lower == "auipc") {
            uint64_t riscv_pc = text_base_addr + i;
            uint64_t target_addr = riscv_pc + decoded.imm;
            
            size_t next_i = i + inst_size;
            bool has_addi = false;
            bool has_ld = false;
            bool is_got_load = false;
            int32_t addi_imm = 0;
            uint64_t got_value = 0;
            
            if (next_i + 2 <= riscv_code.size()) {
                uint16_t next_inst16 = static_cast<uint16_t>(riscv_code[next_i]) |
                                      (static_cast<uint16_t>(riscv_code[next_i + 1]) << 8);
                
                if (!decoder.isCompressed(next_inst16) && next_i + 4 <= riscv_code.size()) {
                    uint32_t next_inst32 = static_cast<uint32_t>(riscv_code[next_i]) |
                                          (static_cast<uint32_t>(riscv_code[next_i + 1]) << 8) |
                                          (static_cast<uint32_t>(riscv_code[next_i + 2]) << 16) |
                                          (static_cast<uint32_t>(riscv_code[next_i + 3]) << 24);
                    
                    RiscvInstruction next_decoded = decoder.decode64(next_inst32);
                    std::string next_mnemonic_lower = next_decoded.mnemonic;
                    for (char& c : next_mnemonic_lower) {
                        c = std::tolower(c);
                    }
                    
                    if (next_mnemonic_lower == "addi" && next_decoded.rs1 == decoded.rd && next_decoded.rd == decoded.rd) {
                        has_addi = true;
                        addi_imm = next_decoded.imm;
                        inst_size += 4;
                    } else if ((next_mnemonic_lower == "ld" || next_mnemonic_lower == "lw") &&
                               next_decoded.rs1 == decoded.rd) {
                        has_ld = true;
                        addi_imm = next_decoded.imm;
                        inst_size += 4;
                        
                        uint64_t got_addr = target_addr + addi_imm;
                        const Section* got_section = nullptr;
                        for (const auto& s : sections) {
                            if (s.name == ".got" || s.name == ".got.plt") {
                                if (got_addr >= s.addr && got_addr < s.addr + s.size) {
                                    got_section = &s;
                                    break;
                                }
                            }
                        }
                        
                        if (got_section && !got_section->data.empty()) {
                            size_t offset = got_addr - got_section->addr;
                            if (offset + 8 <= got_section->data.size()) {
                                got_value = 0;
                                for (int k = 0; k < 8; k++) {
                                    got_value |= static_cast<uint64_t>(got_section->data[offset + k]) << (k * 8);
                                }
                                is_got_load = true;
                            }
                        }
                    } else if ((next_mnemonic_lower == "addi" || next_mnemonic_lower == "addiw") &&
                               next_decoded.rs1 == decoded.rd) {
                        has_ld = true;
                        addi_imm = next_decoded.imm;
                        inst_size += 4;
                    }
                }
            }
            
            if (has_addi || has_ld) {
                target_addr += addi_imm;
            }
            
            uint64_t x64_target_addr = 0;
            if (is_got_load && got_value != 0) {
                x64_target_addr = mapper.mapRiscVToX64(got_value);
            } else {
                x64_target_addr = mapper.mapRiscVToX64(target_addr);
            }
            
            std::stringstream ss_pc, ss_target, ss_x64;
            ss_pc << "0x" << std::hex << riscv_pc;
            ss_target << "0x" << std::hex << target_addr;
            ss_x64 << "0x" << std::hex << x64_target_addr;
            
            Logger::debug("AUIPC: RISC-V PC=" + ss_pc.str() + 
                         ", target=" + ss_target.str() +
                         ", X64 target=" + ss_x64.str() +
                         (has_addi ? " (with ADDI)" : ""));
            
            X64Instruction x64_inst;
            x64_inst.is_branch = false;
            x64_inst.is_call = false;
            
            uint32_t rd = 0;
            if (decoded.rd < 32) {
                const std::array<uint32_t, 32> reg_map = {{
                    X64Reg::RAX, X64Reg::RBX, X64Reg::RSP, X64Reg::RDX,
                    X64Reg::RCX, X64Reg::R8,  X64Reg::R9,  X64Reg::R10,
                    X64Reg::R11, X64Reg::R12, X64Reg::RDI, X64Reg::RSI,
                    X64Reg::R13, X64Reg::R14, X64Reg::R15, X64Reg::RBP,
                    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
                }};
                rd = reg_map[decoded.rd];
            }
            
            if (decoded.rd != 0) {
                bool needs_rex = (rd >= 8) || true;
                if (needs_rex) {
                    x64_inst.bytes.push_back(0x48 | (rd >= 8 ? 0x08 : 0) | (rd >= 8 ? 0x01 : 0));
                }
                x64_inst.bytes.push_back(0xB8 + (rd & 0x7));
                for (int j = 0; j < 8; j++) {
                    x64_inst.bytes.push_back((x64_target_addr >> (j * 8)) & 0xFF);
                }
            }
            
            x64_insts.push_back(x64_inst);
        } else {
            x64_insts = encoder.encode(decoded);
        }
        
        bool is_nop_like = (mnemonic_lower == "addi" && decoded.rd == 0) ||
                           (mnemonic_lower == "nop") ||
                           (mnemonic_lower == "c_nop");
        
        if (x64_insts.empty() && !is_nop_like) {
            stats.failed_instructions++;
            Logger::warning("Failed to encode instruction at offset " + std::to_string(i) + 
                          " (" + decoded.mnemonic + ")");
            i += inst_size;
            continue;
        }

        Logger::debug("Instruction " + decoded.mnemonic + " generated " + 
                     std::to_string(x64_insts.size()) + " X64 instructions");

        size_t inst_x64_start = result.x64_code.size();
        
        for (const auto& x64_inst : x64_insts) {
            Logger::debug("  X64 instruction size: " + std::to_string(x64_inst.bytes.size()) + " bytes");
            result.x64_code.insert(result.x64_code.end(), x64_inst.bytes.begin(), x64_inst.bytes.end());
            if (x64_inst.is_branch) {
                stats.branch_instructions++;
                
                if (x64_inst.branch_offset != 0) {
                    BranchFixup fixup;
                    fixup.x64_source_offset = inst_x64_start + x64_inst.branch_source_offset;
                    fixup.riscv_target_offset = i + x64_inst.branch_offset;
                    fixup.is_call = x64_inst.is_call;
                    branch_fixups.push_back(fixup);
                }
            }
        }

        size_t inst_x64_size = result.x64_code.size() - inst_x64_start;
        
        InstructionMapping mapping;
        mapping.riscv_offset = i;
        mapping.riscv_size = inst_size;
        mapping.x64_offset = x64_offset;
        mapping.x64_size = inst_x64_size;
        result.inst_mappings.push_back(mapping);
        
        x64_offset += inst_x64_size;

        stats.converted_instructions++;
        stats.total_x64_bytes += inst_x64_size;

        i += inst_size;
    }
    
    for (const auto& fixup : branch_fixups) {
        size_t riscv_target = static_cast<size_t>(fixup.riscv_target_offset);
        
        size_t x64_target = 0;
        bool found = false;
        
        for (const auto& mapping : result.inst_mappings) {
            if (mapping.riscv_offset == riscv_target) {
                x64_target = mapping.x64_offset;
                found = true;
                break;
            }
        }
        
        if (!found) {
            for (size_t j = 0; j < result.inst_mappings.size(); j++) {
                if (result.inst_mappings[j].riscv_offset <= riscv_target &&
                    (j + 1 >= result.inst_mappings.size() || result.inst_mappings[j + 1].riscv_offset > riscv_target)) {
                    size_t offset_in_inst = riscv_target - result.inst_mappings[j].riscv_offset;
                    double ratio = static_cast<double>(result.inst_mappings[j].x64_size) / result.inst_mappings[j].riscv_size;
                    x64_target = result.inst_mappings[j].x64_offset + static_cast<size_t>(offset_in_inst * ratio);
                    found = true;
                    break;
                }
            }
        }
        
        if (found && fixup.x64_source_offset + 4 <= result.x64_code.size()) {
            int32_t rel_offset = static_cast<int32_t>(x64_target) - 
                                 static_cast<int32_t>(fixup.x64_source_offset + 4);
            
            result.x64_code[fixup.x64_source_offset] = rel_offset & 0xFF;
            result.x64_code[fixup.x64_source_offset + 1] = (rel_offset >> 8) & 0xFF;
            result.x64_code[fixup.x64_source_offset + 2] = (rel_offset >> 16) & 0xFF;
            result.x64_code[fixup.x64_source_offset + 3] = (rel_offset >> 24) & 0xFF;
            
            Logger::debug("Fixed branch at X64 offset " + std::to_string(fixup.x64_source_offset) +
                         " to target " + std::to_string(x64_target));
        } else {
            Logger::warning("Could not fix branch at X64 offset " + std::to_string(fixup.x64_source_offset));
        }
    }

    return result;
}

void printStatistics(const ConversionStats& stats) {
    std::cout << std::endl;
    std::cout << "=== Conversion Statistics ===" << std::endl;
    std::cout << "Total RISC-V instructions: " << stats.total_instructions << std::endl;
    std::cout << "Successfully converted:    " << stats.converted_instructions << std::endl;
    std::cout << "Failed conversions:        " << stats.failed_instructions << std::endl;
    std::cout << "Branch instructions:       " << stats.branch_instructions << std::endl;
    std::cout << "Syscall conversions:       " << stats.syscall_conversions << std::endl;
    std::cout << std::endl;
    std::cout << "RISC-V code size:          " << stats.total_riscv_bytes << " bytes" << std::endl;
    std::cout << "X64 code size:             " << stats.total_x64_bytes << " bytes" << std::endl;
    
    if (stats.total_riscv_bytes > 0) {
        double ratio = static_cast<double>(stats.total_x64_bytes) / stats.total_riscv_bytes;
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Size expansion ratio:      " << ratio << "x" << std::endl;
    }
    
    std::cout << "Conversion time:           " << std::fixed << std::setprecision(2) 
              << stats.conversion_time_ms << " ms" << std::endl;
    std::cout << "=============================" << std::endl;
}

bool performConversion(const ProgramOptions& options, ConversionStats& stats) {
    auto start_time = std::chrono::high_resolution_clock::now();

    Logger::info("Parsing input ELF file: " + options.input_file);
    
    ElfParser parser;
    if (!parser.parse(options.input_file)) {
        stats.error_message = "Failed to parse ELF file: " + parser.getLastError();
        Logger::error(stats.error_message);
        return false;
    }

    const ElfInfo& elf_info = parser.getElfInfo();
    if (!elf_info.is_valid) {
        stats.error_message = "Invalid ELF file";
        Logger::error(stats.error_message);
        return false;
    }

    if (!parser.isRiscV()) {
        stats.error_message = "Input file is not a RISC-V ELF file";
        Logger::error(stats.error_message);
        return false;
    }

    Logger::info("ELF file parsed successfully");
    Logger::debug("ELF class: " + std::string(parser.is64Bit() ? "64-bit" : "32-bit"));
    std::stringstream ss;
    ss << "0x" << std::hex << elf_info.entry;
    Logger::debug("Entry point: " + ss.str());

    MappingConfig mapping_config;
    mapping_config.code_base_addr = options.code_base_addr;
    mapping_config.data_base_addr = options.data_base_addr;
    mapping_config.page_size = 0x1000;
    mapping_config.preserve_relative_offsets = true;
    mapping_config.align_sections = true;
    mapping_config.code_alignment = 0x1000;
    mapping_config.data_alignment = 0x1000;

    Logger::info("Initializing address mapper");
    AddressMapper mapper;
    mapper.setConfig(mapping_config);
    
    if (!mapper.initialize(parser)) {
        stats.error_message = "Failed to initialize address mapper: " + mapper.getLastError();
        Logger::error(stats.error_message);
        return false;
    }

    const std::vector<Section>& sections = parser.getSections();
    if (!mapper.mapSections(sections)) {
        stats.error_message = "Failed to map sections: " + mapper.getLastError();
        Logger::error(stats.error_message);
        return false;
    }

    const std::vector<Symbol>& symbols = parser.getSymbols();
    if (!symbols.empty()) {
        if (!mapper.mapSymbols(symbols)) {
            Logger::warning("Failed to map some symbols: " + mapper.getLastError());
        }
    }

    const std::vector<Relocation>& relocations = parser.getRelocations();
    if (!relocations.empty()) {
        if (!mapper.processRelocations(relocations)) {
            Logger::warning("Failed to process some relocations: " + mapper.getLastError());
        }
    }

    Logger::info("Address mapping completed");

    RiscvDecoder decoder;
    X64Encoder encoder;
    SyscallConverter syscall_converter;

    ElfGenerator generator;
    generator.setVirtualBaseAddress(mapping_config.code_base_addr);

    const Section* text_section = parser.getTextSection();
    std::vector<uint8_t> all_x64_code;
    ConversionResult conv_result;

    if (text_section) {
        Logger::info("Converting .text section");
        Logger::debug("Text section size: " + std::to_string(text_section->size) + " bytes");

        conv_result = convertInstructions(text_section->data, stats, decoder, encoder, mapper, text_section->addr, sections);
        if (stats.failed_instructions > 0) {
            Logger::warning("Some instructions failed to convert");
        }

        std::stringstream ss2;
        ss2 << "0x" << std::hex << conv_result.x64_code.size();
        Logger::debug("Generated X64 code size: " + ss2.str() + " bytes");

        uint64_t x64_addr = mapper.mapCodeAddress(text_section->addr);
        generator.addTextSection(conv_result.x64_code.data(), conv_result.x64_code.size(), x64_addr);
        
        uint64_t entry_offset = elf_info.entry - text_section->addr;
        uint64_t x64_entry_offset = 0;
        
        std::stringstream ss3;
        ss3 << "0x" << std::hex << text_section->addr;
        Logger::debug("Text section addr: " + ss3.str());
        std::stringstream ss4;
        ss4 << "0x" << std::hex << elf_info.entry;
        Logger::debug("ELF entry: " + ss4.str());
        std::stringstream ss5;
        ss5 << "0x" << std::hex << entry_offset;
        Logger::debug("Entry offset in text: " + ss5.str());
        std::stringstream ss6;
        ss6 << "0x" << std::hex << x64_addr;
        Logger::debug("X64 text addr: " + ss6.str());
        
        for (const auto& mapping : conv_result.inst_mappings) {
            if (mapping.riscv_offset == entry_offset) {
                x64_entry_offset = mapping.x64_offset;
                Logger::debug("Found exact match for entry offset");
                break;
            }
        }
        
        if (x64_entry_offset == 0 && entry_offset > 0) {
            Logger::debug("Searching for entry offset in instruction range");
            for (const auto& mapping : conv_result.inst_mappings) {
                if (mapping.riscv_offset <= entry_offset && 
                    mapping.riscv_offset + mapping.riscv_size > entry_offset) {
                    size_t offset_in_inst = entry_offset - mapping.riscv_offset;
                    double ratio = static_cast<double>(mapping.x64_size) / mapping.riscv_size;
                    x64_entry_offset = mapping.x64_offset + static_cast<size_t>(offset_in_inst * ratio);
                    std::stringstream ss8;
                    ss8 << "0x" << std::hex << mapping.riscv_offset << " size " << std::dec << mapping.riscv_size;
                    Logger::debug("Entry in inst at RISC-V offset " + ss8.str());
                    std::stringstream ss9;
                    ss9 << "0x" << std::hex << x64_entry_offset;
                    Logger::debug("X64 entry offset: " + ss9.str());
                    break;
                }
            }
        }
        
        uint64_t x64_entry = x64_addr + x64_entry_offset;
        generator.setEntryPoint(x64_entry);
        
        all_x64_code = std::move(conv_result.x64_code);
        Logger::info("Text section converted: " + std::to_string(stats.converted_instructions) + 
                    " instructions");
        std::stringstream ss7;
        ss7 << "0x" << std::hex << x64_entry;
        Logger::debug("Entry point: " + ss7.str());
    } else {
        Logger::warning("No .text section found in input file");
    }

    const Section* data_section = parser.getDataSection();
    if (data_section && !data_section->data.empty()) {
        if (data_section->name == ".data") {
            Logger::info("Processing .data section");
            uint64_t x64_addr = mapper.mapDataAddress(data_section->addr);
            std::stringstream ss_data;
            ss_data << "0x" << std::hex << data_section->addr << " -> 0x" << x64_addr;
            Logger::debug("Data section addr mapping: " + ss_data.str());
            generator.addDataSection(data_section->data.data(), 
                                    data_section->data.size(), x64_addr);
        }
    }

    for (const auto& section : sections) {
        if (section.name == ".got" || section.name == ".got.plt") {
            if (!section.data.empty()) {
                Logger::info("Processing " + section.name + " section");
                uint64_t x64_addr = mapper.mapDataAddress(section.addr);
                std::stringstream ss_got;
                ss_got << "0x" << std::hex << section.addr << " -> 0x" << x64_addr;
                Logger::debug(section.name + " section addr mapping: " + ss_got.str());
                generator.addDataSection(section.data.data(),
                                        section.data.size(), x64_addr);
            }
        }
    }

    const Section* bss_section = parser.getBssSection();
    if (bss_section && bss_section->size > 0) {
        Logger::info("Processing .bss section");
        uint64_t x64_addr = mapper.mapDataAddress(bss_section->addr);
        generator.addBssSection(bss_section->size, x64_addr);
    }

    for (const auto& section : sections) {
        if (section.name == ".rodata" && !section.data.empty()) {
            Logger::info("Processing .rodata section");
            uint64_t x64_addr = mapper.mapDataAddress(section.addr);
            std::stringstream ss_rodata;
            ss_rodata << "0x" << std::hex << section.addr << " -> 0x" << x64_addr;
            Logger::debug("Rodata section addr mapping: " + ss_rodata.str());
            generator.addRodataSection(section.data.data(), 
                                      section.data.size(), x64_addr);
        }
    }

    for (const auto& symbol : symbols) {
        if (symbol.name.empty()) continue;
        
        uint64_t x64_addr = 0;
        const SymbolMapping* sym_mapping = mapper.getSymbolMapping(symbol.name);
        if (sym_mapping) {
            x64_addr = sym_mapping->x64_addr;
        }
        
        generator.addSymbol(symbol.name, x64_addr, symbol.size, 
                          symbol.type, symbol.bind, symbol.shndx);
    }

    const std::vector<RelocationEntry>& reloc_entries = mapper.getRelocationEntries();
    for (const auto& reloc : reloc_entries) {
        uint32_t x64_reloc_type = mapper.convertRelocationType(reloc.riscv_type);
        generator.addRelocationForSymbol(".text", reloc.x64_offset,
                                        x64_reloc_type, reloc.symbol_name, 
                                        reloc.addend);
    }

    Logger::info("Generating output file: " + options.output_file);
    
    bool success = false;
    if (options.generate_executable) {
        success = generator.generateExecutable(options.output_file);
    } else {
        success = generator.generateObjectFile(options.output_file);
    }

    if (!success) {
        stats.error_message = "Failed to generate output file: " + generator.getLastError();
        Logger::error(stats.error_message);
        return false;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    stats.conversion_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    Logger::info("Conversion completed successfully");
    
    return true;
}

int main(int argc, char* argv[]) {
    ProgramOptions options;
    
    if (!parseCommandLine(argc, argv, options)) {
        return 1;
    }

    if (options.print_version) {
        printVersion();
        return 0;
    }

    if (options.print_help) {
        printHelp(argv[0]);
        return 0;
    }

    Logger::info("RISC-V to X64 Converter");
    Logger::info("Input:  " + options.input_file);
    Logger::info("Output: " + options.output_file);

    if (!validateInputFile(options.input_file)) {
        return 1;
    }

    ConversionStats stats;
    
    if (!performConversion(options, stats)) {
        if (!stats.error_message.empty()) {
            Logger::error(stats.error_message);
        }
        return 1;
    }

    if (options.show_stats) {
        printStatistics(stats);
    }

    return 0;
}

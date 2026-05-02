#include "converter.h"
#include "riscv_decoder.h"
#include "x64_encoder.h"

namespace riscv_to_x64 {

class Converter::Impl {
public:
    std::string lastError;
    RiscvDecoder decoder;
    X64Encoder encoder;
};

Converter::Converter() : pImpl(new Impl()) {}

Converter::~Converter() {
    delete pImpl;
}

std::vector<uint8_t> Converter::convert(const std::vector<uint8_t>& riscv_instruction) {
    if (riscv_instruction.size() < 4) {
        pImpl->lastError = "Invalid instruction size";
        return {};
    }
    
    uint32_t inst = 0;
    for (size_t i = 0; i < 4; ++i) {
        inst |= static_cast<uint32_t>(riscv_instruction[i]) << (i * 8);
    }
    
    if (!pImpl->decoder.isValid(inst)) {
        pImpl->lastError = "Invalid RISC-V instruction";
        return {};
    }
    
    RiscvInstruction decoded = pImpl->decoder.decode(inst);
    std::vector<X64Instruction> x64_insts = pImpl->encoder.encode(decoded);
    
    std::vector<uint8_t> result;
    for (const auto& x64_inst : x64_insts) {
        result.insert(result.end(), x64_inst.bytes.begin(), x64_inst.bytes.end());
    }
    
    return result;
}

std::string Converter::getLastError() const {
    return pImpl->lastError;
}

}

#ifndef RISCV_TO_X64_CONVERTER_H
#define RISCV_TO_X64_CONVERTER_H

#include <cstdint>
#include <vector>
#include <string>

namespace riscv_to_x64 {

class Converter {
public:
    Converter();
    ~Converter();
    
    std::vector<uint8_t> convert(const std::vector<uint8_t>& riscv_instruction);
    std::string getLastError() const;
    
private:
    class Impl;
    Impl* pImpl;
};

}

#endif

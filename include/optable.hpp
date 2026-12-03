#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

namespace sicxe {

struct OpcodeInfo {
    uint8_t opcode;
    int format; // 1, 2, or 3 (3 also supports +Format 4)
};

class OpTable {
public:
    OpTable();
    std::optional<OpcodeInfo> lookup(const std::string& mnemonic) const;
    std::optional<int> lookupRegister(const std::string& reg) const;
    bool isDirective(const std::string& token) const;

private:
    std::unordered_map<std::string, OpcodeInfo> opcodes_;
    std::unordered_map<std::string, int> registers_;
};

} // namespace sicxe

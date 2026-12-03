#include "optable.hpp"
#include <algorithm>
#include <unordered_set>

namespace sicxe {

static std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

OpTable::OpTable() {
    opcodes_ = {
        // Format 1
        {"FIX",   {0xC4, 1}}, {"FLOAT", {0xC0, 1}}, {"HIO",   {0xF4, 1}},
        {"NORM",  {0xC8, 1}}, {"SIO",   {0xF0, 1}}, {"TIO",   {0xF8, 1}},
        // Format 2
        {"ADDR",  {0x90, 2}}, {"CLEAR", {0xB4, 2}}, {"COMPR", {0xA0, 2}},
        {"DIVR",  {0x9C, 2}}, {"MULR",  {0x98, 2}}, {"RMO",   {0xAC, 2}},
        {"SHIFTL",{0xA4, 2}}, {"SHIFTR",{0xA8, 2}}, {"SUBR",  {0x94, 2}},
        {"SVC",   {0xB0, 2}}, {"TIXR",  {0xB8, 2}},
        // Format 3/4
        {"ADD",   {0x18, 3}}, {"ADDF",  {0x58, 3}}, {"AND",   {0x40, 3}},
        {"COMP",  {0x28, 3}}, {"COMPF", {0x88, 3}}, {"DIV",   {0x24, 3}},
        {"DIVF",  {0x64, 3}}, {"J",     {0x3C, 3}}, {"JEQ",   {0x30, 3}},
        {"JGT",   {0x34, 3}}, {"JLT",   {0x38, 3}}, {"JSUB",  {0x48, 3}},
        {"LDA",   {0x00, 3}}, {"LDB",   {0x68, 3}}, {"LDCH",  {0x50, 3}},
        {"LDF",   {0x70, 3}}, {"LDL",   {0x08, 3}}, {"LDS",   {0x6C, 3}},
        {"LDT",   {0x74, 3}}, {"LDX",   {0x04, 3}}, {"LPS",   {0xD0, 3}},
        {"MUL",   {0x20, 3}}, {"MULF",  {0x60, 3}}, {"OR",    {0x44, 3}},
        {"RD",    {0xD8, 3}}, {"RSUB",  {0x4C, 3}}, {"SSK",   {0xEC, 3}},
        {"STA",   {0x0C, 3}}, {"STB",   {0x78, 3}}, {"STCH",  {0x54, 3}},
        {"STF",   {0x80, 3}}, {"STI",   {0xD4, 3}}, {"STL",   {0x14, 3}},
        {"STS",   {0x7C, 3}}, {"STSW",  {0xE8, 3}}, {"STT",   {0x84, 3}},
        {"STX",   {0x10, 3}}, {"SUB",   {0x1C, 3}}, {"SUBF",  {0x5C, 3}},
        {"TD",    {0xE0, 3}}, {"TIX",   {0x2C, 3}}, {"WD",    {0xDC, 3}},
    };

    registers_ = {
        {"A", 0}, {"X", 1}, {"L", 2}, {"B", 3},
        {"S", 4}, {"T", 5}, {"F", 6}, {"PC", 8}, {"SW", 9}
    };
}

std::optional<OpcodeInfo> OpTable::lookup(const std::string& mnemonic) const {
    auto it = opcodes_.find(toUpper(mnemonic));
    if (it == opcodes_.end()) return std::nullopt;
    return it->second;
}

std::optional<int> OpTable::lookupRegister(const std::string& reg) const {
    auto it = registers_.find(toUpper(reg));
    if (it == registers_.end()) return std::nullopt;
    return it->second;
}

bool OpTable::isDirective(const std::string& token) const {
    static const std::unordered_set<std::string> directives = {
        "START", "END", "BYTE", "WORD", "RESB", "RESW",
        "BASE", "NOBASE", "EQU", "ORG", "LTORG"
    };
    return directives.count(toUpper(token)) > 0;
}

} // namespace sicxe

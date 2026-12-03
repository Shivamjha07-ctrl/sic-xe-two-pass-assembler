#pragma once

#include "optable.hpp"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace sicxe {

struct SourceLine {
    int lineNumber = 0;
    bool isComment = false;
    std::string raw;
    std::string label;
    std::string opcode;
    std::string operand;
    bool extended = false;
    uint32_t address = 0;
    int length = 0;
    std::string objectCode;
};

struct ModificationRecord {
    uint32_t address = 0;
    int halfBytes = 5;
};

struct AssemblyResult {
    std::string programName;
    uint32_t startAddress = 0;
    uint32_t programLength = 0;
    std::map<std::string, uint32_t> symtab;
    std::vector<SourceLine> lines;
    std::vector<std::string> objectRecords;
    std::vector<std::string> errors;

    bool ok() const { return errors.empty(); }
};

class TwoPassAssembler {
public:
    AssemblyResult assemble(const std::string& sourceCode);
    std::string formatListing(const AssemblyResult& res) const;
    std::string formatSymtab(const AssemblyResult& res) const;

private:
    OpTable optab_;

    SourceLine parseLine(const std::string& raw, int lineNo) const;
    int byteDirectiveLength(const std::string& operand, std::string& hexOut, std::string& err) const;
    int evalExpression(const std::string& expr, const std::map<std::string, uint32_t>& symtab,
                       uint32_t locctr, bool& ok) const;
};

} // namespace sicxe

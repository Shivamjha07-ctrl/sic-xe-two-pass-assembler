#include "assembler.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>

int main() {
    sicxe::TwoPassAssembler asmEngine;

    // Test 1: Classic SIC/XE COPY program
    std::ifstream fin("examples/copy_program.asm");
    assert(fin.is_open());
    std::ostringstream ss;
    ss << fin.rdbuf();

    auto res = asmEngine.assemble(ss.str());
    assert(res.ok());
    assert(res.programName == "COPY");
    assert(res.startAddress == 0);
    assert(res.symtab.at("FIRST") == 0x0000);
    assert(res.symtab.at("CLOOP") == 0x0006);
    assert(res.symtab.at("ENDFIL") == 0x001A);
    assert(res.symtab.at("EOF") == 0x002D);
    assert(res.symtab.at("BUFFER") == 0x0036);
    assert(res.symtab.at("RDREC") == 0x1036);

    // Verify specific SIC/XE textbook object codes
    bool foundSTL = false, foundLDB = false, foundJSUB = false, foundCLEAR = false, foundRSUB = false;
    for (const auto& l : res.lines) {
        if (l.label == "FIRST" && l.objectCode == "17202D") foundSTL = true;
        if (l.opcode == "LDB" && l.objectCode == "69202D") foundLDB = true;
        if (l.label == "CLOOP" && l.objectCode == "4B101036") foundJSUB = true;
        if (l.label == "RDREC" && l.objectCode == "B410") foundCLEAR = true;
        if (l.opcode == "RSUB" && l.objectCode == "4F0000") foundRSUB = true;
    }
    assert(foundSTL && foundLDB && foundJSUB && foundCLEAR && foundRSUB);

    // Verify H, T, M, E records exist
    assert(!res.objectRecords.empty());
    assert(res.objectRecords.front().rfind("HCOPY  000000", 0) == 0);
    assert(res.objectRecords.back() == "E000000");

    // Test 2: Duplicate symbol error detection
    auto bad = asmEngine.assemble("DUP START 0\nL1 LDA #1\nL1 STA #2\n END L1\n");
    assert(!bad.ok());

    std::cout << "[PASS] All SIC/XE Two-Pass Assembler tests passed! ("
              << res.objectRecords.size() << " object records generated)\n";
    return 0;
}

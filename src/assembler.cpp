#include "assembler.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

namespace sicxe {

static std::string trim(const std::string& s) {
    size_t b = 0;
    while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    size_t e = s.size();
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

static std::string upperStr(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

static std::string toHex(uint32_t val, int width) {
    std::ostringstream oss;
    oss << std::uppercase << std::hex << std::setfill('0') << std::setw(width) << val;
    return oss.str();
}

SourceLine TwoPassAssembler::parseLine(const std::string& raw, int lineNo) const {
    SourceLine sl;
    sl.lineNumber = lineNo;
    sl.raw = raw;

    std::string t = trim(raw);
    if (t.empty() || t[0] == '.') {
        sl.isComment = true;
        return sl;
    }

    // Strip inline comment starting with '.' outside quotes
    bool inQuote = false;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '\'') inQuote = !inQuote;
        else if (t[i] == '.' && !inQuote) {
            t = trim(t.substr(0, i));
            break;
        }
    }

    // Tokenize up to 3 parts while preserving quoted operands
    std::vector<std::string> tokens;
    size_t i = 0;
    while (i < t.size()) {
        while (i < t.size() && std::isspace(static_cast<unsigned char>(t[i]))) ++i;
        if (i >= t.size()) break;
        size_t start = i;
        bool q = false;
        while (i < t.size() && (q || !std::isspace(static_cast<unsigned char>(t[i])))) {
            if (t[i] == '\'') q = !q;
            ++i;
        }
        tokens.push_back(t.substr(start, i - start));
    }

    if (tokens.empty()) {
        sl.isComment = true;
        return sl;
    }

    auto isOpOrDir = [&](const std::string& tok) {
        std::string clean = (!tok.empty() && tok[0] == '+') ? tok.substr(1) : tok;
        return optab_.lookup(clean).has_value() || optab_.isDirective(clean);
    };

    if (tokens.size() == 1) {
        sl.opcode = tokens[0];
    } else if (tokens.size() == 2) {
        if (isOpOrDir(tokens[0])) {
            sl.opcode = tokens[0];
            sl.operand = tokens[1];
        } else {
            sl.label = tokens[0];
            sl.opcode = tokens[1];
        }
    } else {
        sl.label = tokens[0];
        sl.opcode = tokens[1];
        sl.operand = tokens[2];
    }

    if (!sl.opcode.empty() && sl.opcode[0] == '+') {
        sl.extended = true;
        sl.opcode = sl.opcode.substr(1);
    }
    sl.opcode = upperStr(sl.opcode);
    return sl;
}

int TwoPassAssembler::byteDirectiveLength(const std::string& operand, std::string& hexOut, std::string& err) const {
    hexOut.clear();
    if (operand.size() < 3 || operand[1] != '\'' || operand.back() != '\'') {
        err = "Invalid BYTE operand: " + operand;
        return 0;
    }
    char type = static_cast<char>(std::toupper(static_cast<unsigned char>(operand[0])));
    std::string body = operand.substr(2, operand.size() - 3);
    if (type == 'C') {
        for (unsigned char c : body) {
            hexOut += toHex(c, 2);
        }
        return static_cast<int>(body.size());
    }
    if (type == 'X') {
        if (body.size() % 2 != 0) {
            err = "Odd number of hex digits in BYTE: " + operand;
            return 0;
        }
        hexOut = upperStr(body);
        return static_cast<int>(body.size() / 2);
    }
    err = "Unsupported BYTE prefix in: " + operand;
    return 0;
}

int TwoPassAssembler::evalExpression(const std::string& expr, const std::map<std::string, uint32_t>& symtab,
                                     uint32_t locctr, bool& ok) const {
    ok = true;
    std::string e = trim(expr);
    if (e == "*") return static_cast<int>(locctr);

    size_t minusPos = e.find('-');
    if (minusPos != std::string::npos && minusPos > 0) {
        bool okL = false, okR = false;
        int lhs = evalExpression(e.substr(0, minusPos), symtab, locctr, okL);
        int rhs = evalExpression(e.substr(minusPos + 1), symtab, locctr, okR);
        ok = okL && okR;
        return lhs - rhs;
    }
    size_t plusPos = e.find('+');
    if (plusPos != std::string::npos && plusPos > 0) {
        bool okL = false, okR = false;
        int lhs = evalExpression(e.substr(0, plusPos), symtab, locctr, okL);
        int rhs = evalExpression(e.substr(plusPos + 1), symtab, locctr, okR);
        ok = okL && okR;
        return lhs + rhs;
    }

    auto it = symtab.find(e);
    if (it != symtab.end()) return static_cast<int>(it->second);

    try {
        size_t idx = 0;
        int val = std::stoi(e, &idx, 10);
        if (idx == e.size()) return val;
    } catch (...) {}

    ok = false;
    return 0;
}

AssemblyResult TwoPassAssembler::assemble(const std::string& sourceCode) {
    AssemblyResult res;
    std::istringstream iss(sourceCode);
    std::string rawLine;
    int lineNo = 0;
    while (std::getline(iss, rawLine)) {
        if (!rawLine.empty() && rawLine.back() == '\r') rawLine.pop_back();
        res.lines.push_back(parseLine(rawLine, ++lineNo));
    }

    // ==================== PASS 1 ====================
    uint32_t locctr = 0;
    bool started = false;
    for (auto& sl : res.lines) {
        if (sl.isComment) continue;

        if (!started && sl.opcode == "START") {
            started = true;
            res.programName = sl.label.empty() ? "NONAME" : sl.label;
            res.startAddress = sl.operand.empty() ? 0 : static_cast<uint32_t>(std::stoul(sl.operand, nullptr, 16));
            locctr = res.startAddress;
            sl.address = locctr;
            continue;
        }
        if (!started) {
            started = true;
            res.programName = "NONAME";
            res.startAddress = 0;
        }

        sl.address = locctr;

        if (sl.opcode == "END") {
            break;
        }

        if (sl.opcode == "EQU") {
            if (!sl.label.empty()) {
                bool ok = false;
                int val = evalExpression(sl.operand, res.symtab, locctr, ok);
                if (!ok) res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Cannot resolve EQU " + sl.operand);
                else {
                    res.symtab[sl.label] = static_cast<uint32_t>(val);
                    sl.address = static_cast<uint32_t>(val);
                }
            }
            continue;
        }

        if (sl.opcode == "ORG") {
            bool ok = false;
            int val = evalExpression(sl.operand, res.symtab, locctr, ok);
            if (!ok) res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Invalid ORG operand " + sl.operand);
            else locctr = static_cast<uint32_t>(val);
            continue;
        }

        if (!sl.label.empty()) {
            if (res.symtab.count(sl.label)) {
                res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Duplicate symbol '" + sl.label + "'");
            } else {
                res.symtab[sl.label] = locctr;
            }
        }

        if (sl.opcode == "BASE" || sl.opcode == "NOBASE" || sl.opcode == "LTORG") {
            sl.length = 0;
        } else if (sl.opcode == "WORD") {
            sl.length = 3;
        } else if (sl.opcode == "RESW") {
            sl.length = 3 * std::stoi(sl.operand);
        } else if (sl.opcode == "RESB") {
            sl.length = std::stoi(sl.operand);
        } else if (sl.opcode == "BYTE") {
            std::string hexDummy, err;
            sl.length = byteDirectiveLength(sl.operand, hexDummy, err);
            if (!err.empty()) res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": " + err);
        } else if (auto info = optab_.lookup(sl.opcode)) {
            sl.length = (info->format == 3 && sl.extended) ? 4 : info->format;
        } else {
            res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Unknown opcode '" + sl.opcode + "'");
        }
        locctr += static_cast<uint32_t>(sl.length);
    }

    res.programLength = locctr - res.startAddress;
    if (!res.ok()) return res;

    // ==================== PASS 2 ====================
    bool baseActive = false;
    uint32_t baseReg = 0;
    uint32_t execStart = res.startAddress;
    std::vector<ModificationRecord> modRecords;

    // Text record builder
    std::string curText;
    uint32_t curTextStart = 0;
    bool textOpen = false;
    std::vector<std::string> textRecords;

    auto flushText = [&]() {
        if (textOpen && !curText.empty()) {
            uint32_t byteLen = static_cast<uint32_t>(curText.size() / 2);
            textRecords.push_back("T" + toHex(curTextStart, 6) + toHex(byteLen, 2) + curText);
        }
        curText.clear();
        textOpen = false;
    };

    auto appendText = [&](uint32_t addr, const std::string& obj) {
        if (obj.empty()) return;
        if (!textOpen || (curText.size() + obj.size()) > 60 || (curTextStart + curText.size() / 2) != addr) {
            flushText();
            curTextStart = addr;
            textOpen = true;
        }
        curText += obj;
    };

    for (auto& sl : res.lines) {
        if (sl.isComment || sl.opcode == "START" || sl.opcode == "EQU" || sl.opcode == "ORG" || sl.opcode == "LTORG")
            continue;

        if (sl.opcode == "END") {
            if (!sl.operand.empty() && res.symtab.count(sl.operand)) {
                execStart = res.symtab.at(sl.operand);
            }
            break;
        }
        if (sl.opcode == "BASE") {
            if (res.symtab.count(sl.operand)) {
                baseActive = true;
                baseReg = res.symtab.at(sl.operand);
            } else {
                res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Undefined BASE symbol '" + sl.operand + "'");
            }
            continue;
        }
        if (sl.opcode == "NOBASE") {
            baseActive = false;
            continue;
        }
        if (sl.opcode == "RESW" || sl.opcode == "RESB") {
            flushText();
            continue;
        }
        if (sl.opcode == "WORD") {
            bool ok = false;
            int val = evalExpression(sl.operand, res.symtab, sl.address, ok);
            if (!ok) {
                res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Invalid WORD operand '" + sl.operand + "'");
                continue;
            }
            sl.objectCode = toHex(static_cast<uint32_t>(val) & 0xFFFFFFU, 6);
            appendText(sl.address, sl.objectCode);
            continue;
        }
        if (sl.opcode == "BYTE") {
            std::string hexOut, err;
            byteDirectiveLength(sl.operand, hexOut, err);
            sl.objectCode = hexOut;
            appendText(sl.address, sl.objectCode);
            continue;
        }

        auto info = optab_.lookup(sl.opcode);
        if (!info) continue;

        if (info->format == 1) {
            sl.objectCode = toHex(info->opcode, 2);
            appendText(sl.address, sl.objectCode);
        } else if (info->format == 2) {
            std::string r1s = sl.operand, r2s;
            size_t comma = sl.operand.find(',');
            if (comma != std::string::npos) {
                r1s = trim(sl.operand.substr(0, comma));
                r2s = trim(sl.operand.substr(comma + 1));
            }
            auto r1 = optab_.lookupRegister(r1s);
            int r2val = 0;
            if (!r2s.empty()) {
                auto r2 = optab_.lookupRegister(r2s);
                r2val = r2 ? *r2 : std::stoi(r2s);
            }
            if (!r1) {
                res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Invalid register '" + r1s + "'");
                continue;
            }
            uint32_t code = (static_cast<uint32_t>(info->opcode) << 8) |
                            ((static_cast<uint32_t>(*r1) & 0xFU) << 4) |
                            (static_cast<uint32_t>(r2val) & 0xFU);
            sl.objectCode = toHex(code, 4);
            appendText(sl.address, sl.objectCode);
        } else {
            // Format 3 or 4
            if (sl.opcode == "RSUB") {
                uint32_t code = (static_cast<uint32_t>(info->opcode | 0x03U) << 16);
                sl.objectCode = toHex(code, 6);
                appendText(sl.address, sl.objectCode);
                continue;
            }

            std::string op = sl.operand;
            uint32_t n = 1, i = 1, x = 0, b = 0, p = 0, e = sl.extended ? 1U : 0U;

            if (!op.empty() && op[0] == '#') {
                n = 0; i = 1; op = op.substr(1);
            } else if (!op.empty() && op[0] == '@') {
                n = 1; i = 0; op = op.substr(1);
            }

            size_t comma = op.find(',');
            if (comma != std::string::npos) {
                std::string idxReg = upperStr(trim(op.substr(comma + 1)));
                if (idxReg == "X") x = 1;
                op = trim(op.substr(0, comma));
            }

            bool isSymbol = res.symtab.count(op) > 0;
            int targetVal = 0;
            if (isSymbol) {
                targetVal = static_cast<int>(res.symtab.at(op));
            } else {
                bool ok = false;
                targetVal = evalExpression(op, res.symtab, sl.address, ok);
                if (!ok) {
                    res.errors.push_back("Line " + std::to_string(sl.lineNumber) + ": Undefined symbol '" + op + "'");
                    continue;
                }
            }

            if (sl.extended) {
                uint32_t code = (static_cast<uint32_t>((info->opcode & 0xFCU) | (n << 1) | i) << 24) |
                                ((x << 23) | (b << 22) | (p << 21) | (e << 20)) |
                                (static_cast<uint32_t>(targetVal) & 0xFFFFFU);
                sl.objectCode = toHex(code, 8);
                if (isSymbol) {
                    modRecords.push_back({sl.address + 1, 5});
                }
            } else {
                int disp = 0;
                if (!isSymbol && n == 0 && i == 1) {
                    // Immediate constant
                    disp = targetVal;
                } else {
                    int pc = static_cast<int>(sl.address + 3);
                    int pcDisp = targetVal - pc;
                    if (pcDisp >= -2048 && pcDisp <= 2047) {
                        p = 1;
                        disp = pcDisp;
                    } else if (baseActive && (targetVal - static_cast<int>(baseReg)) >= 0 &&
                               (targetVal - static_cast<int>(baseReg)) <= 4095) {
                        b = 1;
                        disp = targetVal - static_cast<int>(baseReg);
                    } else {
                        res.errors.push_back("Line " + std::to_string(sl.lineNumber) +
                                             ": Displacement out of range for '" + sl.operand + "' (use +Format 4)");
                        continue;
                    }
                }
                uint32_t code = (static_cast<uint32_t>((info->opcode & 0xFCU) | (n << 1) | i) << 16) |
                                ((x << 15) | (b << 14) | (p << 13) | (e << 12)) |
                                (static_cast<uint32_t>(disp) & 0xFFFU);
                sl.objectCode = toHex(code, 6);
            }
            appendText(sl.address, sl.objectCode);
        }
    }

    flushText();

    // Header Record
    std::string pname = res.programName.substr(0, 6);
    while (pname.size() < 6) pname.push_back(' ');
    res.objectRecords.push_back("H" + pname + toHex(res.startAddress, 6) + toHex(res.programLength, 6));
    for (const auto& tr : textRecords) res.objectRecords.push_back(tr);
    for (const auto& mr : modRecords) {
        res.objectRecords.push_back("M" + toHex(mr.address, 6) + toHex(mr.halfBytes, 2));
    }
    res.objectRecords.push_back("E" + toHex(execStart, 6));

    return res;
}

std::string TwoPassAssembler::formatListing(const AssemblyResult& res) const {
    std::ostringstream oss;
    oss << "LINE  LOC     SOURCE                                   OBJECT CODE\n";
    oss << "----  ------  ---------------------------------------  -----------\n";
    for (const auto& sl : res.lines) {
        oss << std::setw(4) << sl.lineNumber << "  ";
        if (sl.isComment || sl.opcode == "END" || sl.opcode == "BASE" || sl.opcode == "NOBASE") {
            oss << "        ";
        } else {
            oss << toHex(sl.address, 6) << "  ";
        }
        oss << std::left << std::setw(40) << sl.raw << " " << sl.objectCode << std::right << "\n";
    }
    return oss.str();
}

std::string TwoPassAssembler::formatSymtab(const AssemblyResult& res) const {
    std::ostringstream oss;
    oss << "SYMBOL          ADDRESS\n";
    oss << "--------------  -------\n";
    for (const auto& [sym, addr] : res.symtab) {
        oss << std::left << std::setw(15) << sym << " " << toHex(addr, 6) << std::right << "\n";
    }
    return oss.str();
}

} // namespace sicxe

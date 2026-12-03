#include "assembler.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: sicxe_asm <input.asm> [-o <output_prefix>]\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outPrefix = "output";
    for (int i = 2; i < argc; ++i) {
        if (std::string(argv[i]) == "-o" && i + 1 < argc) {
            outPrefix = argv[++i];
        }
    }

    std::ifstream fin(inputPath);
    if (!fin) {
        std::cerr << "Error: Cannot open input file: " << inputPath << "\n";
        return 1;
    }
    std::ostringstream buf;
    buf << fin.rdbuf();

    sicxe::TwoPassAssembler assembler;
    auto result = assembler.assemble(buf.str());

    if (!result.ok()) {
        std::cerr << "Assembly failed with " << result.errors.size() << " error(s):\n";
        for (const auto& e : result.errors) std::cerr << "  - " << e << "\n";
        return 2;
    }

    std::ofstream fobj(outPrefix + ".obj");
    for (const auto& rec : result.objectRecords) fobj << rec << "\n";

    std::ofstream flst(outPrefix + ".lst");
    flst << assembler.formatListing(result);

    std::ofstream fsym(outPrefix + ".sym");
    fsym << assembler.formatSymtab(result);

    std::cout << "Assembled '" << result.programName << "' (" << result.programLength
              << " bytes) -> " << outPrefix << ".{obj,lst,sym}\n";
    return 0;
}

# SIC/XE Two-Pass Assembler (C++17)

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)

A complete **Two-Pass SIC/XE Assembler** written in modern C++17 by **Shivam Kumar Jha** (`Shivamjha07-ctrl`).  
It translates SIC/XE assembly source programs into standard H/T/M/E object code, producing an intermediate file, symbol table (`SYMTAB`), literal table (`LITTAB`), and formatted assembly listing.

## Features
- **Pass 1:** Location counter (`LOCCTR`) tracking, symbol table (`SYMTAB`) construction, duplicate-symbol detection, `WORD`/`RESW`/`RESB`/`BYTE`/`BASE`/`NOBASE`/`EQU`/`ORG`/`LTORG` directive handling, and literal pool collection.
- **Pass 2:** Full instruction encoding for **Format 1, Format 2, Format 3 (PC-relative & Base-relative), and Format 4 (extended 20-bit)** instructions.
- **Addressing Modes:** Simple (`n=1, i=1`), Immediate (`n=0, i=1`), Indirect (`n=1, i=0`), Indexed (`x=1`), PC-relative (`p=1`), Base-relative (`b=1`), and Extended (`e=1`).
- **Object Program Output:** Generates Header (`H`), Text (`T`, max 30 bytes per record), Modification (`M` for Format 4 relocatable addresses), and End (`E`) records.

## Project Structure
```text
sic-xe-two-pass-assembler/
├── include/
│   ├── assembler.hpp      # TwoPassAssembler class & data structures
│   └── optable.hpp        # Full SIC/XE OPTAB & register table
├── src/
│   ├── optable.cpp        # Opcode & register lookup implementation
│   ├── assembler.cpp      # Pass 1 & Pass 2 engine
│   └── main.cpp           # CLI entry point
├── examples/
│   └── copy_program.asm   # Classic SIC/XE sample program
├── tests/
│   └── test_assembler.cpp # Automated C++ unit & integration tests
├── CMakeLists.txt
├── Makefile
└── LICENSE
```

## Build & Run
```bash
make
./bin/sicxe_asm examples/copy_program.asm -o build/copy
```
This writes:
- `build/copy.obj` — SIC/XE Object Program (`H`/`T`/`M`/`E` records)
- `build/copy.lst` — Assembly listing with LOCCTR, source, and object code
- `build/copy.sym` — Symbol table dump

## Run Tests
```bash
make test
```

## Author
**Shivam Kumar Jha** — B.Tech. ECE, Birla Institute of Technology, Mesra  
GitHub: [@Shivamjha07-ctrl](https://github.com/Shivamjha07-ctrl) | Email: `jhas5984@gmail.com`

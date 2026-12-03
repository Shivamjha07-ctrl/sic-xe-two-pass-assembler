# SIC/XE Two-Pass Assembler — System Architecture & Roadmap

## 1. Two-Pass Translation Pipeline

```mermaid
flowchart LR
    SRC[.asm Source] --> P1[Pass 1: Lexer & LOCCTR]
    P1 --> SYM[(SYMTAB)]
    P1 --> INT[Parsed Intermediate IR]
    OPT[(OPTAB / RegTab)] --> P1
    OPT --> P2[Pass 2: NI-XBPE Encoder]
    SYM --> P2
    INT --> P2
    P2 --> OBJ[.obj H/T/M/E Program]
    P2 --> LST[.lst Assembly Listing]
```

## 2. Instruction Encoding Matrix
| Format | Size | Bit Layout | Supported Addressing |
| :--- | :---: | :--- | :--- |
| Format 1 | 1 byte | `op[8]` | Implicit (`FIX`, `FLOAT`, `NORM`) |
| Format 2 | 2 bytes | `op[8] | r1[4] | r2[4]` | Register-to-register (`CLEAR`, `COMPR`, `TIXR`, `ADDR`) |
| Format 3 | 3 bytes | `op[6] n i x b p e | disp[12]` | Simple, Immediate `#`, Indirect `@`, Indexed `,X`, PC-rel (`-2048..2047`), Base-rel (`0..4095`) |
| Format 4 | 4 bytes | `op[6] n i x b p e | addr[20]` | Extended `+` 20-bit direct with automatic `M` relocation record |

## 3. Future Scope & Industrial Roadmap
- **Linking Loader (`sicxe_ld`):** Implement two-pass relocating linking loader supporting `EXTDEF`, `EXTREF`, and `CSECT` control sections (`D`/`R` object records).
- **Macro Preprocessor:** Add `MACRO`/`MEND` expansion with positional/keyword parameters and unique local-label generation.
- **Interactive Cycle-Accurate VM:** Execute assembled `.obj` files with register/memory trace inspection for systems-programming education.

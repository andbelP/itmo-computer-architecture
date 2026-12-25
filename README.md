# ITMO Computer Architecture

Computer Architecture course at ITMO University (2026). **C++ / SystemVerilog / Logisim.**

Five lab projects, one per course module.

## ISA — RISC-V Disassembler (`isa/`)
Disassembler for RISC-V ELF binaries, written in C++20/23.
- ELF32 parsing: headers, section table, `.text` / `.symtab` / `.strtab`
- Decoding of all RV32I instruction formats (R / I / S / B / U / J)
- Symbol resolution: branch targets mapped to function labels
- Monadic error propagation with `std::expected`

## Floating-Point Emulation (`floating/`)
Software FPU emulator in C++.
- IEEE 754 single (FP32) and half (FP16) precision
- AI formats: FP8 `E4M3FN`, `E5M2`, `E2M1`
- Fused Multiply-Add (FMA), 4 rounding modes, subnormals, signed zeros, NaNs

## Fixed-Point Arithmetic (`fixed/`)
Fixed-point number library in C++23.
- Configurable integer / fraction bit split, two's complement
- 4 rounding modes; safe division via `std::expected`

## CPU Cache Simulator (`verilog/`)
Set-associative cache model in SystemVerilog.
- Write-back / write-allocate policies
- LRU and Bit-PLRU replacement, memory-controller FSM with bus arbitration
- Self-checking testbench

## Blowfish Cipher Circuit (`logisim/`)
Hardware implementation of the Blowfish block cipher in Logisim.
- 16-round Feistel network, 4 S-boxes, P-array key schedule
- Python reference model for verification

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "ElfFile.hpp"

bool LoadStoreJalr(const std::string& str) {
    return str == "lb" || str == "lh" || str == "lw" || str == "lbu" ||
           str == "lhu" || str == "sb" || str == "sh" || str == "sw" ||
           str == "jalr";
}

std::string PrepareInstruction(const Instruction& instruction) {
    auto args = instruction.args;

    if (args.size() == 1) {
        return std::format("   {:05x}:\t{:08x}\t{:>7}\n", instruction.address,
                           instruction.raw_instr, args[0]);
    }

    if (args.size() == 4 && (LoadStoreJalr(args[0]))) {
        return std::format("   {:05x}:\t{:08x}\t{:>7}\t{}, {}({})\n",
                           instruction.address, instruction.raw_instr, args[0],
                           args[1], args[2], args[3]);
    }

    if (args.size() == 3) {
        return std::format("   {:05x}:\t{:08x}\t{:>7}\t{}, {}\n",
                           instruction.address, instruction.raw_instr, args[0],
                           args[1], args[2]);
    }

    if (args.size() == 4) {
        return std::format("   {:05x}:\t{:08x}\t{:>7}\t{}, {}, {}\n",
                           instruction.address, instruction.raw_instr, args[0],
                           args[1], args[2], args[3]);
    }

    return std::format("   {:05x}:\t{:08x}\t{:>7}\n", instruction.address,
                       instruction.raw_instr, "unknown_instruction");
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Invalid count of args";
        return 1;
    }

    std::filesystem::path elf_file_path(argv[1]);
    std::filesystem::path output_file_path(argv[2]);

    ElfFile file(elf_file_path);
    auto res = file.ReadFile();
    if (!res) {
        std::cerr << res.error();
        return 1;
    }

    std::fstream output_file(output_file_path, std::ios::out);
    if (!output_file.is_open()) {
        std::cerr << "cant open output file";
        return 1;
    }

    auto instructions = file.GetInstructions();
    auto labels = file.GetLabels();

    output_file << ".text\n";

    for (const auto& instruction : instructions) {
        auto label_it = labels.find(instruction.address);
        if (label_it != labels.end()) {
            output_file << std::format("{:08x}   <{}>:\n", instruction.address,
                                       label_it->second);
        }

        output_file << PrepareInstruction(instruction);
    }

    auto symtab = file.GetSymbolsInDetails();

    output_file << "\n.symtab\n";
    output_file << "Symbol Value              Size Type     Bind     Vis       "
                   "Index Name\n";

    for (auto& symbol : symtab) {
        output_file << std::format(
            "[{:4}] 0x{:<15X} {:5} {:<8} {:<8} {:<8} {:>6} {}\n", symbol.index,
            symbol.value, symbol.size, symbol.type, symbol.bind, symbol.vis,
            symbol.sect_index, symbol.name);
    }
}
#pragma once

#include <expected>
#include <unordered_map>
#include <filesystem>
#include <string>
#include <vector>

#include "Instruction.hpp"
#include "ElfStructs32.hpp"




class ElfFile{

    std::filesystem::path path_;

    bool read_ = false;

    std::unordered_map<uint32_t, std::string> labels_;
    std::vector<Instruction> instructions_;

    ElfHeader32 header_;

    std::vector<SymbolInDetails> full_symbols;

    std::vector<ElfSectionHeader32> section_headers_;

    std::unordered_map<std::string, int> section_header_indexes_;



    std::expected<void, std::string> ReadHeader(std::ifstream& stream);
    
    std::expected<void, std::string> ReadSectionHeaders(std::ifstream& stream);

    std::expected<void, std::string> ReadLabels(std::ifstream& stream);

    std::expected<void, std::string> ReadInstructions(std::ifstream& stream);

    std::expected<void, std::string> DefineUndefinedLabels(std::ifstream& stream);


public:

    ElfFile(std::filesystem::path path) : path_(path){}

    std::expected<void, std::string> ReadFile();

    std::expected<std::vector<Instruction>, std::string> GetInstructions() const;
    std::expected<std::unordered_map<uint32_t, std::string>, std::string> GetLabels() const;
    std::expected<std::vector<SymbolInDetails>, std::string> GetSymbolsInDetails() const;


};
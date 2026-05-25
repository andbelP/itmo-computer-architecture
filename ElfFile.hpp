#pragma once

#include <expected>
#include <unordered_map>
#include <filesystem>
#include <string>
#include <vector>

#include "Instruction.hpp"



class ElfFile{

    std::filesystem::path path_;

    bool read_ = false;

    std::unordered_map<uint32_t, std::string> labels_;
    std::vector<Instruction> instructions_;

public:

    ElfFile(std::filesystem::path path) : path_(path){}

    std::expected<void, std::string> ReadFile();

    std::expected<std::vector<Instruction>, std::string> GetInstructions() const;
    std::expected<std::unordered_map<uint32_t, std::string>, std::string> GetLabels() const;


};
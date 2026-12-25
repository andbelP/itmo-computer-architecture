#pragma once

#include <string>
#include <cstdint>

struct Instruction{

    std::uint32_t address;
    std::uint32_t raw_instr;
    std::vector<std::string> args;

};
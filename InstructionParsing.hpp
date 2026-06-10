#pragma once

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>
#include <vector>
#include <optional>
#include <unordered_map>



std::vector<std::string> ParseInstructionInt32(std::uint32_t instruction, std::uint32_t address, const std::unordered_map<uint32_t, std::string>& labels);
std::optional<std::uint32_t> GetLabelAddressIfNX(std::uint32_t instruction, std::uint32_t address, const std::unordered_map<uint32_t, std::string>& labels);
#include <fstream>

#include "ElfFile.hpp"
#include "ElfHeader32.hpp"

std::expected<void, std::string> ElfFile::ReadFile() {

    std::ifstream file;
    file.open(path_, std::ios::binary);
    if(!file.is_open()){
        return std::unexpected("cant open file");
    }

    ElfHeader32 header{};

    file.read(reinterpret_cast<char*>(header.e_ident), 16);

    file.read(reinterpret_cast<char*>(&header.e_type), 2);
    file.read(reinterpret_cast<char*>(&header.e_machine), 2);

    file.read(reinterpret_cast<char*>(&header.e_version), 4);
    file.read(reinterpret_cast<char*>(&header.e_entry), 4);
    file.read(reinterpret_cast<char*>(&header.e_phoff), 4);
    file.read(reinterpret_cast<char*>(&header.e_shoff), 4);
    file.read(reinterpret_cast<char*>(&header.e_flags), 4);

    file.read(reinterpret_cast<char*>(&header.e_ehsize), 2);
    file.read(reinterpret_cast<char*>(&header.e_phentsize),2);
    file.read(reinterpret_cast<char*>(&header.e_phnum), 2);
    file.read(reinterpret_cast<char*>(&header.e_shentsize), 2);
    file.read(reinterpret_cast<char*>(&header.e_shnum), 2);
    file.read(reinterpret_cast<char*>(&header.e_shstrndx), 2);

    if(!file.good()){
        return std::unexpected("invalid elf file structure");
    }

    

    

    return {};
}
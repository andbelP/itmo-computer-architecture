#include "ElfFile.hpp"

#include <fstream>

#include "ElfStructs32.hpp"
#include "InstructionParsing.hpp"
#include "PropagateExpected.hpp"

namespace {

std::string ParseSymbolType(std::uint8_t st_info) {
    std::uint8_t symbol_type = st_info & 0xF;
    switch (symbol_type) {
        case 0:
            return "NOTYPE";
        case 1:
            return "OBJECT";
        case 2:
            return "FUNC";
        case 3:
            return "SECTION";
        case 4:
            return "FILE";
        case 5:
            return "COMMON";
        case 6:
            return "TLS";
        default:
            return "UNDEFINED";
    }
}

std::string ParseSymbolBind(std::uint8_t st_info) {
    switch (st_info >> 4) {
        case 0:
            return "LOCAL";
        case 1:
            return "GLOBAL";
        case 2:
            return "WEAK";
        default:
            return "UNDEFINED";
    }       
}

std::string ParseSymbolVisibility(std::uint8_t st_other) {
    switch (st_other & 0b11) {
        case 0:
            return "DEFAULT";
        case 1:
            return "INTERNAL";
        case 2:
            return "HIDDEN";
        case 3:
            return "PROTECTED";
        default:
            return "UNDEFINED";
    }
}

std::string ParseSymbolSectionIndex(std::uint16_t st_shndx) {
    if (st_shndx == 0) {
        return "UNDEF";
    }
    if (st_shndx == 0xfff1) {
        return "ABS";
    }
    if (st_shndx == 0xfff2) {
        return "COMMON";
    }
    return std::to_string(st_shndx);
}

std::string ParseSymbolName(const ElfSymbol& symbol,
                            const std::vector<char>& symtab_names_bytes) {
    std::size_t pos = symbol.st_name;

    return std::string(symtab_names_bytes.data() + pos);
}

SymbolInDetails ParseSymbolDetails(
    const ElfSymbol& symbol, std::uint32_t index,
    const std::vector<char>& symtab_names_bytes) {
    return SymbolInDetails{
        index,
        symbol.st_value,
        symbol.st_size,
        ParseSymbolType(symbol.st_info),
        ParseSymbolBind(symbol.st_info),
        ParseSymbolVisibility(symbol.st_other),
        ParseSymbolSectionIndex(symbol.st_shndx),
        std::string(symtab_names_bytes.data() + symbol.st_name)};
}

}  // namespace

std::expected<void, std::string> ElfFile::ReadHeader(std::ifstream& file) {
    file.seekg(0);

    ElfHeader32& header = header_;

    file.read(reinterpret_cast<char*>(header.e_ident), 16);

    file.read(reinterpret_cast<char*>(&header.e_type), 2);
    file.read(reinterpret_cast<char*>(&header.e_machine), 2);

    file.read(reinterpret_cast<char*>(&header.e_version), 4);
    file.read(reinterpret_cast<char*>(&header.e_entry), 4);
    file.read(reinterpret_cast<char*>(&header.e_phoff), 4);
    file.read(reinterpret_cast<char*>(&header.e_shoff), 4);
    file.read(reinterpret_cast<char*>(&header.e_flags), 4);

    file.read(reinterpret_cast<char*>(&header.e_ehsize), 2);
    file.read(reinterpret_cast<char*>(&header.e_phentsize), 2);
    file.read(reinterpret_cast<char*>(&header.e_phnum), 2);
    file.read(reinterpret_cast<char*>(&header.e_shentsize), 2);
    file.read(reinterpret_cast<char*>(&header.e_shnum), 2);
    file.read(reinterpret_cast<char*>(&header.e_shstrndx), 2);

    if (!file.good()) {
        return std::unexpected("invalid elf file structure");
    }

    return {};
}

std::expected<void, std::string> ElfFile::ReadSectionHeaders(
    std::ifstream& file) {
    file.seekg(header_.e_shoff);

    section_headers_.resize(header_.e_shnum);

    for (int i = 0; i < header_.e_shnum; i++) {
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_name), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_type), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_flags), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_addr), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_offset), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_size), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_link), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_info), 4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_addralign),
                  4);
        file.read(reinterpret_cast<char*>(&section_headers_[i].sh_entsize), 4);
    }

    if (!file.good()) {
        return std::unexpected("invalid elf file structure");
    }

    return {};
}

std::expected<std::vector<ElfSymbol>, std::string> GetSymbols(
    std::ifstream& file, ElfSectionHeader32& symtab_sh) {
    file.seekg(symtab_sh.sh_offset);
    std::vector<ElfSymbol> symbols(symtab_sh.sh_size / symtab_sh.sh_entsize);
    for (int i = 0; i < symbols.size(); i++) {
        file.read(reinterpret_cast<char*>(&symbols[i].st_name), 4);
        file.read(reinterpret_cast<char*>(&symbols[i].st_value), 4);
        file.read(reinterpret_cast<char*>(&symbols[i].st_size), 4);
        file.read(reinterpret_cast<char*>(&symbols[i].st_info), 1);
        file.read(reinterpret_cast<char*>(&symbols[i].st_other), 1);
        file.read(reinterpret_cast<char*>(&symbols[i].st_shndx), 2);
    }
    return symbols;
}

std::expected<void, std::string> ElfFile::ReadLabels(std::ifstream& file) {
    auto it = section_header_indexes_.find(".symtab");
    if (it == section_header_indexes_.end()) {
        return std::unexpected("cant find .symtab section");
    }

    ElfSectionHeader32& symtab_section = section_headers_[(*it).second];

    auto symbols_res = GetSymbols(file, symtab_section);
    PROPAGATE_EXPECTED(symbols_res);

    std::vector<ElfSymbol> symbols = std::move(symbols_res.value());

    ElfSectionHeader32& symtab_names_section =
        section_headers_[symtab_section.sh_link];

    std::vector<char> symtab_names_bytes(symtab_names_section.sh_size);
    file.seekg(symtab_names_section.sh_offset);
    file.read(symtab_names_bytes.data(), symtab_names_bytes.size());

    if (!file.good()) {
        return std::unexpected("cant read symtab names");
    }

    ElfSectionHeader32& text_section =
        section_headers_[section_header_indexes_[".text"]];

    for (int i = 0; i < symbols.size(); i++) {
        if (symbols[i].st_value >= text_section.sh_addr &&
            symbols[i].st_value < text_section.sh_addr + text_section.sh_size) {
            std::string symb_name =
                symtab_names_bytes.data() + symbols[i].st_name;

            labels_[symbols[i].st_value] = symb_name;
        }
        full_symbols.push_back(
            ParseSymbolDetails(symbols[i], i, symtab_names_bytes));
    }

    return {};
}

std::expected<void, std::string> ElfFile::DefineUndefinedLabels(
    std::ifstream& file) {
    ElfSectionHeader32& text_section =
        section_headers_[section_header_indexes_[".text"]];

    uint32_t instruction_num;
    file.seekg(text_section.sh_offset);

    int curr_instr_ind = 0;

    for (uint32_t i = 0; i < text_section.sh_size / 4; i++) {
        file.read(reinterpret_cast<char*>(&instruction_num), 4);
        if (!file.good()) {
            return std::unexpected("invalid elf file. not enough instructions");
        }
        auto target = GetLabelAddressIfNX(
            instruction_num, text_section.sh_addr + 4 * i, labels_);
        if (target.has_value()) {
            labels_[*target] = "L" + std::to_string(curr_instr_ind++);
        }
    }

    return {};
}

std::expected<void, std::string> ElfFile::ReadInstructions(
    std::ifstream& file) {
    ElfSectionHeader32& text_section =
        section_headers_[section_header_indexes_[".text"]];

    uint32_t instruction_num;
    file.seekg(text_section.sh_offset);

    instructions_.reserve(text_section.sh_size / 4);

    for (uint32_t i = 0; i < text_section.sh_size / 4; i++) {
        file.read(reinterpret_cast<char*>(&instruction_num), 4);
        if (!file.good()) {
            return std::unexpected("invalid elf file. not enough instructions");
        }
        Instruction ready_instruction = Instruction{
            text_section.sh_addr + 4 * i, instruction_num,
            ParseInstructionInt32(instruction_num, text_section.sh_addr + 4 * i,
                                  labels_)};
        instructions_.push_back(ready_instruction);
    }

    return {};
}

std::expected<void, std::string> ElfFile::ReadFile() {
    if (read_) {
        return {};
    }

    std::ifstream file;
    file.open(path_, std::ios::binary);
    if (!file.is_open()) {
        return std::unexpected("cant open file");
    }

    auto res = ReadHeader(file);
    PROPAGATE_EXPECTED(res);

    res = ReadSectionHeaders(file);
    PROPAGATE_EXPECTED(res);

    ElfSectionHeader32& shstrtab = section_headers_[header_.e_shstrndx];

    std::vector<char> section_header_names_bytes(shstrtab.sh_size);

    file.seekg(shstrtab.sh_offset);

    file.read(section_header_names_bytes.data(), shstrtab.sh_size);

    for (int i = 0; i < section_headers_.size(); i++) {
        std::string section_header_name =
            section_header_names_bytes.data() + section_headers_[i].sh_name;
        section_header_indexes_[section_header_name] = i;
    }

    res = ReadLabels(file);
    PROPAGATE_EXPECTED(res);

    res = DefineUndefinedLabels(file);
    PROPAGATE_EXPECTED(res);

    res = ReadInstructions(file);
    PROPAGATE_EXPECTED(res);

    read_ = true;
    return {};
}

std::expected<std::vector<Instruction>, std::string> ElfFile::GetInstructions()
    const {
    return instructions_;
}

std::expected<std::unordered_map<uint32_t, std::string>, std::string>
ElfFile::GetLabels() const {
    return labels_;
}

std::expected<std::vector<SymbolInDetails>, std::string> ElfFile::GetSymbolsInDetails() const{
    return full_symbols;
}
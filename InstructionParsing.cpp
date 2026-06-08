#include <cstdint>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <unordered_map>

namespace {

int32_t SignExtend(uint32_t num, uint8_t cnt_bits) {
    int32_t res = num;
    if (num & (1 << (cnt_bits - 1))) {
        res |= ((1 << (32 - cnt_bits)) - 1) << cnt_bits;
    }
    return res;
}

std::string registers[32] = {
    "zero", "ra", "sp", "gp", "tp",  "t0",  "t1", "t2", "s0", "s1", "a0",
    "a1",   "a2", "a3", "a4", "a5",  "a6",  "a7", "s2", "s3", "s4", "s5",
    "s6",   "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};

std::string ParseFenceMode(uint8_t mask) {
    std::string ans;
    if (mask & 0b1000) {
        ans += 'i';
    }
    if (mask & 0b100) {
        ans += 'o';
    }
    if (mask & 0b10) {
        ans += 'r';
    }
    if (mask & 0b1) {
        ans += 'w';
    }
    return ans;
}

std::string ParseIType(std::uint32_t instruction) {
    std::uint32_t orig_instruction = instruction;
    std::uint8_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint8_t rd = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint8_t funct3 = instruction & ((1 << 3) - 1);
    instruction >>= 3;

    std::uint8_t rs1 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint16_t imm_raw = instruction & ((1 << 12) - 1);
    std::int32_t imm = SignExtend(imm_raw, 12);

    switch (opcode) {
        case 0b0000011: {
            switch (funct3) {
                case 0b000:
                    return "lb " + registers[rd] + ", " + std::to_string(imm) +
                           "(" + registers[rs1] + ")";

                case 0b001:
                    return "lh " + registers[rd] + ", " + std::to_string(imm) +
                           "(" + registers[rs1] + ")";

                case 0b010:
                    return "lw " + registers[rd] + ", " + std::to_string(imm) +
                           "(" + registers[rs1] + ")";

                case 0b100:
                    return "lbu " + registers[rd] + ", " + std::to_string(imm) +
                           "(" + registers[rs1] + ")";

                case 0b101:
                    return "lhu " + registers[rd] + ", " + std::to_string(imm) +
                           "(" + registers[rs1] + ")";

                default:
                    return "unknown_instruction";
            }
        }

        case 0b0010011: {
            switch (funct3) {
                case 0b000:
                    return "addi " + registers[rd] + ", " + registers[rs1] +
                           ", " + std::to_string(imm);

                case 0b010:
                    return "slti " + registers[rd] + ", " + registers[rs1] +
                           ", " + std::to_string(imm);

                case 0b011:
                    return "sltiu " + registers[rd] + ", " + registers[rs1] +
                           ", " + std::to_string(imm);

                case 0b100:
                    return "xori " + registers[rd] + ", " + registers[rs1] +
                           ", " + std::to_string(imm);

                case 0b110:
                    return "ori " + registers[rd] + ", " + registers[rs1] +
                           ", " + std::to_string(imm);

                case 0b111:
                    return "andi " + registers[rd] + ", " + registers[rs1] +
                           ", " + std::to_string(imm);

                case 0b001: {
                    std::uint8_t uimm = imm_raw & ((1 << 5) - 1);
                    std::uint8_t funct7 = (imm_raw >> 5) & ((1 << 7) - 1);

                    if (funct7 != 0b0000000) {
                        return "unknown_instruction";
                    }

                    return "slli " + registers[rd] + ", " + registers[rs1] +
                           ", " + std::to_string(uimm);
                }

                case 0b101: {
                    std::uint8_t uimm = imm_raw & ((1 << 5) - 1);
                    std::uint8_t funct7 = (imm_raw >> 5) & ((1 << 7) - 1);

                    switch (funct7) {
                        case 0b0000000:
                            return "srli " + registers[rd] + ", " +
                                   registers[rs1] + ", " + std::to_string(uimm);

                        case 0b0100000:
                            return "srai " + registers[rd] + ", " +
                                   registers[rs1] + ", " + std::to_string(uimm);

                        default:
                            return "unknown_instruction";
                    }
                }

                default:
                    return "unknown_instruction";
            }
        }

        case 0b1100111: {
            if (funct3 != 0b000) {
                return "unknown_instruction";
            }

            return "jalr " + registers[rd] + ", " + std::to_string(imm) + "(" +
                   registers[rs1] + ")";
        }

        case 0b1110011: {
            if (funct3 != 0 || rd != 0 || rs1 != 0) {
                return "unknown_instruction";
            }
            if (imm_raw == 0) {
                return "ecall";
            } else if (imm_raw == 1) {
                return "ebreak";
            }
            return "unknown_instruction";
        }

        case 0b0001111: {
            if (funct3 != 0) {
                return "unknown_instruction";
            }
            uint32_t pred = (orig_instruction >> 24) & ((1 << 4) - 1);
            uint32_t succ = (orig_instruction >> 20) & ((1 << 4) - 1);

            uint32_t fm = (orig_instruction >> 28) & 0b1111;

            if (fm == 0b1000 && pred == 0b0011 && succ == 0b0011) {
                return "fence.tso";
            }

            return "fence " + ParseFenceMode(pred) + ", " +
                   ParseFenceMode(succ);
        }

        default:
            return "unknown_instruction";
    }
}

std::string ParseRType(std::uint32_t instruction) {
    std::uint8_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint8_t rd = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint8_t funct3 = instruction & ((1 << 3) - 1);
    instruction >>= 3;

    std::uint8_t rs1 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint8_t rs2 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint8_t funct7 = instruction & ((1 << 7) - 1);

    if (opcode != 0b0110011) {
        return "unknown_instruction";
    }

    switch (funct7) {
        case 0b0000000: {
            switch (funct3) {
                case 0b000:
                    return "add " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b001:
                    return "sll " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b010:
                    return "slt " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b011:
                    return "sltu " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b100:
                    return "xor " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b101:
                    return "srl " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b110:
                    return "or " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b111:
                    return "and " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                default:
                    return "unknown_instruction";
            }
        }
        case 0b0100000: {
            switch (funct3) {
                case 0b000:
                    return "sub " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b101:
                    return "sra " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                default:
                    return "unknown_instruction";
            }
        }
        case 0b01: {
            switch (funct3) {
                case 0b000:
                    return "mul " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b001:
                    return "mulh " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b010:
                    return "mulhsu " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b011:
                    return "mulhu " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b100:
                    return "div " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b101:
                    return "divu " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b110:
                    return "rem " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];

                case 0b111:
                    return "remu " + registers[rd] + ", " + registers[rs1] +
                           ", " + registers[rs2];
                default:
                    return "unknown_instruction";
            }
        }

        default:
            return "unknown_instruction";
    }
}

std::string ParseSType(std::uint32_t instruction) {
    std::uint8_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint8_t imm_4_0 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint8_t funct3 = instruction & ((1 << 3) - 1);
    instruction >>= 3;

    std::uint8_t rs1 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint8_t rs2 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint8_t imm_11_5 = instruction & ((1 << 7) - 1);

    std::uint16_t imm_raw = (imm_11_5 << 5) | imm_4_0;
    std::int32_t imm = SignExtend(imm_raw, 12);

    if (opcode != 0b0100011) {
        return "unknown_instruction";
    }

    switch (funct3) {
        case 0b000: {
            return "sb " + registers[rs2] + ", " + std::to_string(imm) + "(" +
                   registers[rs1] + ")";
        }

        case 0b001: {
            return "sh " + registers[rs2] + ", " + std::to_string(imm) + "(" +
                   registers[rs1] + ")";
        }

        case 0b010: {
            return "sw " + registers[rs2] + ", " + std::to_string(imm) + "(" +
                   registers[rs1] + ")";
        }

        default: {
            return "unknown_instruction";
        }
    }
}

std::string ParseBType(
    std::uint32_t instruction, std::uint32_t address,
    const std::unordered_map<uint32_t, std::string>& labels) {
    std::uint32_t original_instruction = instruction;

    std::uint32_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint32_t imm11 = instruction & 1;
    instruction >>= 1;

    std::uint32_t imm_4_1 = instruction & ((1 << 4) - 1);
    instruction >>= 4;

    std::uint32_t funct3 = instruction & ((1 << 3) - 1);
    instruction >>= 3;

    std::uint32_t rs1 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint32_t rs2 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint32_t imm_10_5 = instruction & ((1 << 6) - 1);
    instruction >>= 6;

    std::uint32_t imm_12 = instruction & 1;

    std::uint32_t imm_raw =
        (imm_12 << 12) | (imm11 << 11) | (imm_10_5 << 5) | (imm_4_1 << 1);

    auto imm = SignExtend(imm_raw, 13);
    std::uint32_t target = address + imm;

    if (opcode != 0b1100011) {
        return "unknown_instruction";
    }

    std::string label;

    auto it = labels.find(target);
    if (it != labels.end()) {
        label = it->second;
    } else {
        return "unknown_instruction";
    }

    switch (funct3) {
        case 0b000: {
            return "beq " + registers[rs1] + ", " + registers[rs2] + ", " +
                   label;
        }

        case 0b001: {
            return "bne " + registers[rs1] + ", " + registers[rs2] + ", " +
                   label;
        }

        case 0b100: {
            return "blt " + registers[rs1] + ", " + registers[rs2] + ", " +
                   label;
        }

        case 0b101: {
            return "bge " + registers[rs1] + ", " + registers[rs2] + ", " +
                   label;
        }

        case 0b110: {
            return "bltu " + registers[rs1] + ", " + registers[rs2] + ", " +
                   label;
        }

        case 0b111: {
            return "bgeu " + registers[rs1] + ", " + registers[rs2] + ", " +
                   label;
        }

        default: {
            return "unknown_instruction";
        }
    }
}

std::string ParseUType(std::uint32_t instruction) {
    std::uint8_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint8_t rd = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint32_t imm = instruction & ((1 << 20) - 1);

    switch (opcode) {
        case 0b0110111: {
            return "lui " + registers[rd] + ", " + std::to_string(imm);
        }

        case 0b0010111: {
            return "auipc " + registers[rd] + ", " + std::to_string(imm);
        }

        default: {
            return "unknown_instruction";
        }
    }
}

std::string ParseJType(
    std::uint32_t instruction, std::uint32_t address,
    const std::unordered_map<uint32_t, std::string>& labels) {
    std::uint8_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint8_t rd = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint32_t imm_19_12 = instruction & ((1 << 8) - 1);
    instruction >>= 8;

    std::uint32_t imm_11 = instruction & 1;
    instruction >>= 1;

    std::uint32_t imm_10_1 = instruction & ((1 << 10) - 1);
    instruction >>= 10;

    std::uint32_t imm_20 = instruction & 1;

    std::uint32_t imm_raw =
        (imm_20 << 20) | (imm_19_12 << 12) | (imm_11 << 11) | (imm_10_1 << 1);

    auto imm = SignExtend(imm_raw, 21);

    std::uint32_t target = address + imm;

    if (opcode != 0b1101111) {
        return "unknown_instruction";
    }

    auto it = labels.find(target);
    if (it == labels.end()) {
        return "unknown_instruction";
    }

    std::string label = it->second;

    return "jal " + registers[rd] + ", " + label;
}

std::optional<std::uint32_t> GetLabelAddressBType(
    std::uint32_t instruction, std::uint32_t address,
    const std::unordered_map<uint32_t, std::string>& labels) {
    std::uint32_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint32_t imm11 = instruction & 1;
    instruction >>= 1;

    std::uint32_t imm_4_1 = instruction & ((1 << 4) - 1);
    instruction >>= 4;

    std::uint32_t funct3 = instruction & ((1 << 3) - 1);
    instruction >>= 3;

    std::uint32_t rs1 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint32_t rs2 = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint32_t imm_10_5 = instruction & ((1 << 6) - 1);
    instruction >>= 6;

    std::uint32_t imm_12 = instruction & 1;

    std::uint32_t imm_raw =
        (imm_12 << 12) | (imm11 << 11) | (imm_10_5 << 5) | (imm_4_1 << 1);

    auto imm = SignExtend(imm_raw, 13);
    std::uint32_t target = address + imm;

    if (opcode != 0b1100011) {
        return std::nullopt;
    }
    if (funct3 != 0b000 && funct3 != 0b001 && funct3 != 0b100 &&
        funct3 != 0b101 && funct3 != 0b110 && funct3 != 0b111) {
        return std::nullopt;
    }

    auto it = labels.find(target);
    if (it != labels.end()) {
        return std::nullopt;
    }
    return target;
}

std::optional<std::uint32_t> GetLabelAddressJType(
    std::uint32_t instruction, std::uint32_t address,
    const std::unordered_map<uint32_t, std::string>& labels) {
    std::uint8_t opcode = instruction & ((1 << 7) - 1);
    instruction >>= 7;

    std::uint8_t rd = instruction & ((1 << 5) - 1);
    instruction >>= 5;

    std::uint32_t imm_19_12 = instruction & ((1 << 8) - 1);
    instruction >>= 8;

    std::uint32_t imm_11 = instruction & 1;
    instruction >>= 1;

    std::uint32_t imm_10_1 = instruction & ((1 << 10) - 1);
    instruction >>= 10;

    std::uint32_t imm_20 = instruction & 1;

    std::uint32_t imm_raw =
        (imm_20 << 20) | (imm_19_12 << 12) | (imm_11 << 11) | (imm_10_1 << 1);

    auto imm = SignExtend(imm_raw, 21);

    std::uint32_t target = address + imm;

    if (opcode != 0b1101111) {
        return std::nullopt;
    }

    auto it = labels.find(target);
    if (it == labels.end()) {
        return target;
    }
    return std::nullopt;
}

}  // namespace

std::string ParseInstructionInt32(
    std::uint32_t instruction, std::uint32_t address,
    const std::unordered_map<uint32_t, std::string>& labels) {
    std::uint8_t opcode = instruction & ((1 << 7) - 1);
    switch (opcode) {
        case 0b10011:
        case 0b1100111:
        case 0b0001111:
        case 0b1110011:
        case 0b11: {
            return ParseIType(instruction);
        }
        case 0b110111:
        case 0b10111: {
            return ParseUType(instruction);
        }
        case 0b100011: {
            return ParseSType(instruction);
        }
        case 0b110011: {
            return ParseRType(instruction);
        }
        case 0b1100011: {
            return ParseBType(instruction, address, labels);
        }
        case 0b1101111: {
            return ParseJType(instruction, address, labels);
        }
        default: {
            return "unknown_instruction";
        }
    }
}

std::optional<std::uint32_t> GetLabelAddressIfNX(
    std::uint32_t instruction, std::uint32_t address,
    const std::unordered_map<uint32_t, std::string>& labels) {
    std::uint8_t opcode = instruction & ((1 << 7) - 1);

    switch (opcode) {
        case 0b1100011:
            return GetLabelAddressBType(instruction, address, labels);
        case 0b1101111:
            return GetLabelAddressJType(instruction, address, labels);
        default:
            return std::nullopt;
    }
}
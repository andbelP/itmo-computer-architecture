#include <expected>
#include <string>

#include "I_floating_point.hpp"
#include "expected_checks.hpp"
#include "floats_fabric.hpp"

std::string toLower(const std::string& str) {
    std::string result = str;
    for (int i = 0; i < str.size(); i++) {
        if (str[i] <= 'Z' && str[i] >= 'A') {
            result[i] = (str[i] + ('a' - 'A'));
        }
    }
    return result;
}

std::string toUpper(const std::string& str) {
    std::string result = str;
    for (int i = 0; i < str.size(); i++) {
        if (str[i] <= 'z' && str[i] >= 'a') {
            result[i] = (str[i] + ('A' - 'a'));
        }
    }
    return result;
}

std::expected<uint32_t, std::string> parseHexNum(const std::string& str) {
    if (str.length() <= 2 || str[0] != '0' || str[1] != 'x') {
        return std::unexpected("HEX number must starts from 0x");
    }

    uint32_t result = 0;
    std::string digits = "0123456789abcdef";

    for (int i = 0; i < str.size() - 2; i++) {
        result +=
            (digits.find(str[i + 2])) * (1 << (4 * (str.length() - 2 - i - 1)));
    }

    return result;
}

std::expected<Operation2, std::string> parseOperation2(char op) {
    switch (op) {
        case '+': {
            return Operation2::kPlus;
        }
        case '-': {
            return Operation2::kMinus;
        }
        case '*': {
            return Operation2::kMult;
        }
        case '/': {
            return Operation2::kDiv;
        }
        default: {
            return std::unexpected("Undefined operation");
        }
    }
}

std::expected<Operation3, std::string> parseOperation3(std::string op) {
    if (op == "fma") {
        return Operation3::kFMA;
    } else if (op == "mad") {
        return Operation3::kMAD;
    } else {
        return std::unexpected("undefined operation");
    }
}

std::expected<Rounding, std::string> parseRounding(char rounding_char) {
    switch (rounding_char) {
        case '0': {
            return Rounding::kZero;
        }
        case '1': {
            return Rounding::kEven;
        }
        case '2': {
            return Rounding::kPlusInf;
        }
        case '3': {
            return Rounding::kMinusInf;
        }
        default: {
            return std::unexpected("Undefined rounding digit");
        }
    }
}

std::expected<std::unique_ptr<IFloatingPoing>, std::string> executeOperation(
    Operation2 op, const IFloatingPoing& first, const IFloatingPoing& second) {
    switch (op) {
        case Operation2::kPlus: {
            return std::move(first + second);
        }
        case Operation2::kMinus: {
            return std::move(first - second);
        }
        case Operation2::kMult: {
            return std::move(first * second);
        }
        case Operation2::kDiv: {
            return std::move(first / second);
        }
    }
    return std::unexpected("undefined operation");
}

std::expected<std::unique_ptr<IFloatingPoing>, std::string> executeOperation(
    Operation3 op, const IFloatingPoing& first, const IFloatingPoing& second,
    const IFloatingPoing& third) {
    switch (op) {
        case Operation3::kMAD: {
            return std::move(first.mad(second, third));
        }
        case Operation3::kFMA: {
            return std::move(first.fma(second, third));
        }
    }
    return std::unexpected("undefined operation");
}

std::expected<Format, std::string> parseFormat(const std::string& format) {
    if (format == "h") {
        return Format::kHalf;
    } else if (format == "s") {
        return Format::kSingle;
    } else if (format == "e5m2") {
        return Format::kE5M2;
    } else if (format == "e4m3fn") {
        return Format::kE4M3FN;
    } else if (format == "e2m1") {
        return Format::kE2M1;
    } else {
        return std::unexpected("unexpected format");
    }
}

int main(int argc, char** argv) {
    auto format_expected = parseFormat(argv[1]);
    CHECK_EXPECTED(format_expected);

    auto rounding_expected = parseRounding(argv[2][0]);
    CHECK_EXPECTED(rounding_expected);

    FloatsFabric float_fabric;

    switch (argc) {
        case 4: {
            auto hex_expected = parseHexNum(toLower(argv[3]));
            CHECK_EXPECTED(hex_expected);

            auto flt_expected = float_fabric.createFloat(
                format_expected.value(), hex_expected.value(),
                rounding_expected.value());
            CHECK_EXPECTED(flt_expected);

            std::cout << toLower(flt_expected.value()->getNormalizedValue())
                      << " " << flt_expected.value()->getHexValue() << "\n";
            return 0;
        }
        case 6: {
            auto op_expected = parseOperation2(argv[3][0]);
            CHECK_EXPECTED(op_expected);

            auto first_expected = parseHexNum(toLower(argv[4]));
            CHECK_EXPECTED(first_expected);

            auto first_operand = float_fabric.createFloat(
                format_expected.value(), first_expected.value(),
                rounding_expected.value());
            CHECK_EXPECTED(first_operand);

            auto second_expected = parseHexNum(toLower(argv[5]));
            CHECK_EXPECTED(second_expected);

            auto second_operand = float_fabric.createFloat(
                format_expected.value(), second_expected.value(),
                rounding_expected.value());
            CHECK_EXPECTED(second_operand);

            auto result_expected =
                executeOperation(op_expected.value(), *(first_operand.value()),
                                 *(second_operand.value()));
            CHECK_EXPECTED(result_expected);

            std::cout << toLower(
                             (result_expected.value())->getNormalizedValue())
                      << ' ' << (result_expected.value())->getHexValue()
                      << "\n";
            return 0;
        }
        case 7: {
            auto op_expected = parseOperation3(argv[3]);
            CHECK_EXPECTED(op_expected);

            auto first_expected = parseHexNum(toLower(argv[4]));
            CHECK_EXPECTED(first_expected);

            auto first_operand = float_fabric.createFloat(
                format_expected.value(), first_expected.value(),
                rounding_expected.value());
            CHECK_EXPECTED(first_operand);

            auto second_expected = parseHexNum(toLower(argv[5]));
            CHECK_EXPECTED(second_expected);

            auto second_operand = float_fabric.createFloat(
                format_expected.value(), second_expected.value(),
                rounding_expected.value());
            CHECK_EXPECTED(second_operand);

            auto third_expected = parseHexNum(toLower(argv[6]));
            CHECK_EXPECTED(second_expected);

            auto third_operand = float_fabric.createFloat(
                format_expected.value(), third_expected.value(),
                rounding_expected.value());
            CHECK_EXPECTED(second_operand);

            auto result_expected = executeOperation(
                op_expected.value(), *(first_operand.value()),
                *(second_operand.value()), *(third_operand.value()));
            CHECK_EXPECTED(result_expected);

            std::cout << toLower(
                             (result_expected.value())->getNormalizedValue())
                      << ' ' << (result_expected.value())->getHexValue()
                      << "\n";
            break;
        }
        default:
            std::cerr << "Invalid count of args...";
            return 1;
    }
}
#include <cmath>
#include <expected>
#include <iostream>

#include "fixed_point.hpp"
#include "validation_macroses.hpp"

enum class Operation { kPlus, kMinus, kMult, kDiv };

void toLower(std::string& str) {
    for (int i = 0; i < str.size(); i++) {
        if (str[i] <= 'Z' && str[i] >= 'A') {
            str[i] = (str[i] + ('a' - 'A'));
        }
    }
}

std::expected<std::pair<int, int>, std::string> parseNumbers(
    const std::string& str) {

    std::pair<int, int> result{};
    int ind = 0;

    while (ind < str.size() && str[ind] != '.') {
        if (!std::isdigit(str[ind])) {
            return std::unexpected("Not a digit");
        }

        result.first *= 10;
        result.first += (str[ind] - '0');
        ind++;
    }


    if (str[ind] != '.' || ind == str.size()) {
        return std::unexpected("invalid format");
    }

    ind++;

    while (ind < str.size()) {

        if (!std::isdigit(str[ind])) {
            return std::unexpected("Not a digit");
        }

        result.second *= 10;
        result.second += (str[ind] - '0');
        ind++;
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
        if (str[i + 2] > 'f' || str[i + 2] < '0') {
            return std::unexpected("invalid hex digit");
        }
        result += (digits.find(str[i + 2])) * (1<< (4*(str.length() - 2 - i - 1)));
    }

    return result;
}

std::expected<Operation, std::string> parseOperation(char op) {
    switch (op) {
        case '+': {
            return Operation::kPlus;
        }
        case '-': {
            return Operation::kMinus;
        }
        case '*': {
            return Operation::kMult;
        }
        case '/': {
            return Operation::kDiv;
        }
        default: {
            return std::unexpected("Undefined operation");
        }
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

std::expected<FixedPointNum, std::string> ExecuteOperation(
    Operation op, const FixedPointNum& first, const FixedPointNum& second) {
    switch (op) {
        case Operation::kPlus: {
            return first + second;
        }
        case Operation::kMinus: {
            return first - second;
        }
        case Operation::kMult: {
            return first * second;
        }
        case Operation::kDiv: {
            return first / second;
        }
    }
    return std::unexpected("undefined operation");
}

int main(int argc, char** argv) {
    if (argc != 4 && argc != 6) {
        std::cerr << "Not enough args";
        return 1;
    }

    auto config_res = parseNumbers(argv[1]);
    CHECK_EXPECTED(config_res);
    auto config = config_res.value();

    auto rounding_res = parseRounding(argv[2][0]);
    CHECK_EXPECTED(rounding_res);
    auto rounding = rounding_res.value();

    uint32_t num{};
    if (argc == 4) {
        std::string number_str = argv[3];
        toLower(number_str);
        auto num_parsed = parseHexNum(number_str);
        CHECK_EXPECTED(num_parsed);

        num = num_parsed.value();
        FixedPointNum number(num, rounding, config.first, config.second);

        std::cout << number;

    } else if (argc == 6) {
        auto op = parseOperation(argv[3][0]);
        CHECK_EXPECTED(op);

        std::string number_str = argv[4];
        toLower(number_str);
        auto first_uint = parseHexNum(number_str);
        CHECK_EXPECTED(first_uint);

        number_str = argv[5];
        toLower(number_str);
        auto second_uint = parseHexNum(number_str);
        CHECK_EXPECTED(second_uint);

        FixedPointNum first_operand(first_uint.value(), rounding, config.first,
                                    config.second);
        FixedPointNum second_operand(second_uint.value(), rounding,
                                     config.first, config.second);

        auto result =
            ExecuteOperation(op.value(), first_operand, second_operand);
        if (!result) {
            std::cout << result.error();
            return 0;
        }

        std::cout << result.value();
    }
}
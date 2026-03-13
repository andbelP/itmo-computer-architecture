#include "to_hex.hpp"
std::string toHex(uint32_t num) {
    std::string digits = "0123456789ABCDEF";
    std::string res;
    while (num > 0) {
        res = digits[num % 16] + res;
        num /= 16;
    }
    return res;
}
#include "e4m3fn.hpp"

#include <algorithm>
#include <string>

bool E4M3FN::isNan() const { return raw_exp == 0xF && raw_mant != 0; }

bool E4M3FN::isInf() const { return raw_exp == 0xF && raw_mant == 0; }

std::string E4M3FN::getNormalizedValue() const {
    if (raw_exp == 0 && raw_mant == 0) {
        return sign ? "-0x0.0p+0" : "0x0.0p+0";
    }

    std::string result = sign ? "-" : "";

    int32_t bias = 7;

    uint8_t mant_copy = raw_mant;
    int32_t real_exp;

    if (raw_exp != 0) {
        mant_copy |= (1 << 3);
        real_exp = raw_exp - bias;
    } else {
        mant_copy <<= 1;
        real_exp = 1 - bias;
    }

    result += "0x1.";
    mant_copy &= 0x7;
    auto hx = toHex(mant_copy << 1);
    while (hx.length() < 1) hx = "0" + hx;
    result += hx;

    result += "p" + ((real_exp >= 0) ? ("+" + std::to_string(real_exp))
                                     : std::to_string(real_exp));

    return result;
}

std::string E4M3FN::getHexValue() const {
    auto hx = toHex(num_);
    return "0x" + hx;
}
#include "e5m2.hpp"

#include <algorithm>
#include <string>

bool E5M2::isNan() const { return raw_exp == 0x1F && raw_mant != 0; }

bool E5M2::isInf() const { return raw_exp == 0x1F && raw_mant == 0; }

std::string E5M2::getNormalizedValue() const {
    if (raw_exp == 0 && raw_mant == 0) {
        return sign ? "-0x0.0p+0" : "0x0.0p+0";
    }

    std::string result = sign ? "-" : "";

    int32_t bias = 15;

    uint8_t mant_copy = raw_mant;
    int32_t real_exp;

    if (raw_exp != 0) {
        mant_copy |= (1 << 2);
        real_exp = raw_exp - bias;
    } else {
        mant_copy <<= 1;
        real_exp = 1 - bias;
    }

    result += "0x1.";
    mant_copy &= 0x3;
    auto hx = toHex(mant_copy << 2);
    while (hx.length() < 1) hx = "0" + hx;
    result += hx;

    result += "p" + ((real_exp >= 0) ? ("+" + std::to_string(real_exp))
                                     : std::to_string(real_exp));

    return result;
}

std::string E5M2::getHexValue() const {
    auto hx = toHex(num_);
    return "0x" + hx;
}
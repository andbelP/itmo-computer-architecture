#include "e5m2.hpp"

#include <algorithm>
#include <string>

bool E5M2::isNan() const { return raw_exp == 0x1F && raw_mant != 0; }

bool E5M2::isInf() const { return raw_exp == 0x1F && raw_mant == 0; }

std::string E5M2::getNormalizedValue() const {
    if (isNan()) {
        return "nan";
    }
    if (isInf()) {
        return sign ? "-inf" : "inf";
    }
    if (raw_exp == 0 && raw_mant == 0) {
        return sign ? "-0x0.0p+0" : "0x0.0p+0";
    }

    std::string result = sign ? "-" : "";
    int32_t bias = 15;
    uint32_t mant_copy;
    int32_t real_exp;

    if (raw_exp == 0) {
        mant_copy = raw_mant;
        real_exp = 1 - bias;
    } else {
        mant_copy = (1u << 2) | raw_mant;
        real_exp = static_cast<int32_t>(raw_exp) - bias;
    }

    while (mant_copy && mant_copy < (1 << 2)) {
        mant_copy <<= 1;
        --real_exp;
    }
    while (mant_copy >= (1 << 3)) {
        mant_copy >>= 1;
        ++real_exp;
    }

    uint8_t frac = static_cast<uint8_t>(mant_copy & ((1 << 2) - 1));
    result += "0x1.";
    auto hx = toHex(static_cast<uint32_t>(frac) << 2);
    while (hx.length() < 1) {
        hx = "0" + hx;
    }
    result += hx;
    result += "p" + ((real_exp >= 0) ? ("+" + std::to_string(real_exp))
                                     : std::to_string(real_exp));
    return result;
}

std::string E5M2::getHexValue() const {
    auto hx = toHex(num_);
    while (hx.length() < 2) {
        hx = "0" + hx;
    }
    return "0x" + hx;
}
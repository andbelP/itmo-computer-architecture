#include "e4m3fn.hpp"

#include <algorithm>
#include <string>

bool E4M3FN::isNan() const { return raw_exp == 0xF && raw_mant != 0; }

bool E4M3FN::isInf() const { return raw_exp == 0xF && raw_mant == 0; }

std::string E4M3FN::getNormalizedValue() const {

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
    int32_t bias = 7;
    uint32_t mant_int;
    int32_t real_exp;
    
    if (raw_exp == 0) {
        mant_int = raw_mant;
        real_exp = -6;
    } else {
        mant_int = (1u << 3) | raw_mant;
        real_exp = static_cast<int32_t>(raw_exp) - bias;
    }
    
    while (mant_int && mant_int < (1 << 3)) {
        mant_int <<= 1;
        --real_exp;
    }
    while (mant_int >= (1 << 4)) {
        mant_int >>= 1;
        ++real_exp;
    }
    
    uint8_t frac = static_cast<uint8_t>(mant_int & ((1 << 3) - 1)); 
    result += "0x1.";
    
    auto hx = toHex(static_cast<uint32_t>(frac) << 1);
    while (hx.length() < 1) {
        hx = "0" + hx;
    }
    result += hx;
    
    result += "p" + ((real_exp >= 0) ? ("+" + std::to_string(real_exp))
                                     : std::to_string(real_exp));
    return result;

}

std::string E4M3FN::getHexValue() const {
    auto hx = toHex(num_);
    while (hx.length() < 2) {
        hx = "0" + hx;
    }
    return "0x" + hx;
}
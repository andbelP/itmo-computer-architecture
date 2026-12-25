#pragma once

#include <cstdint>

#include "I_floating_point.hpp"
#include "to_hex.hpp"

class E5M2 : public IFloatingPoing {
    uint8_t num_{};
    bool sign;
    uint8_t raw_exp{};
    uint8_t raw_mant{};

    mutable int32_t exp{};
    mutable uint8_t mant{};

    void processExpMant() const;

   public:
    E5M2(uint8_t num, Rounding rounding) : IFloatingPoing(rounding) {
        num_ = num;
        sign = (num_ >> 7) & 1;
        raw_exp = (num_ >> 2) & 0x1F;
        raw_mant = num_ & 0x3;
    }

    bool isNan() const;
    bool isInf() const;

    std::string getNormalizedValue() const override;
    std::string getHexValue() const override;
};
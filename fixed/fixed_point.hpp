#pragma once

#include <cstdint>
#include <expected>
#include <iostream>

enum class Rounding { kZero, kEven, kPlusInf, kMinusInf };

class FixedPointNum {
    unsigned cnt_integer_, cnt_fraction_;
    uint32_t num_;
    Rounding rounding_;

    std::string getDecimal() const noexcept;
    FixedPointNum getTwosComplement() const noexcept;
    bool isNegative() const noexcept;

    void normalize() noexcept;

   public:
    FixedPointNum() = default;
    FixedPointNum(const uint32_t& num, Rounding rounding, unsigned cnt_integer,
                  unsigned cnt_fraction)
        : num_(num),
          cnt_integer_(cnt_integer),
          cnt_fraction_(cnt_fraction),
          rounding_(rounding) {
        normalize();
    }
    friend std::ostream& operator<<(std::ostream& stream,
                                    const FixedPointNum&) noexcept;

    FixedPointNum operator+(const FixedPointNum& other) const noexcept;
    FixedPointNum operator-(const FixedPointNum& other) const noexcept;
    FixedPointNum operator*(const FixedPointNum& other) const noexcept;
    std::expected<FixedPointNum, std::string> operator/(
        const FixedPointNum& other) const noexcept;
};
#include <cmath>
#include <string>

#include "fixed_point.hpp"

uint64_t roundNumber(uint64_t number, int cnt_to_round, Rounding rounding,
                     bool negative) {
    uint64_t mask = (1ull << cnt_to_round) - 1;
    uint64_t to_round = number & mask;
    if (to_round == 0 || cnt_to_round == 0) {
        return number;
    }
    switch (rounding) {
        case Rounding::kZero: {
            return number & ~mask;
        }

        case Rounding::kMinusInf: {
            if (!negative) {
                return number & ~mask;
            } else {
                return (number + (1ull << cnt_to_round)) & ~mask;
            }
        }

        case Rounding::kPlusInf: {
            if (!negative) {
                return (number + (1ull << cnt_to_round)) & ~mask;
            } else {
                return number & ~mask;
            }
        }

        case Rounding::kEven: {
            if (to_round < (1ull << (cnt_to_round - 1))) {
                return number & ~mask;
            } else if (to_round > (1ull << (cnt_to_round - 1))) {
                return (number + (1ull << cnt_to_round)) & ~mask;
            } else {
                if ((number & (1ull << cnt_to_round)) == 0) {
                    return number & ~mask;
                } else {
                    return (number + (1ull << cnt_to_round)) & ~mask;
                }
            }
        }
    }
}

uint64_t roundNumberAfterDiv(uint64_t quotient, uint64_t divisor,
                             uint64_t remainder, Rounding rounding,
                             bool is_negative) {
    if (remainder == 0) {
        return quotient;
    }
    switch (rounding) {
        case (Rounding::kPlusInf): {
            if (is_negative) {
                return quotient;
            } else {
                return quotient + 1;
            }
        }
        case (Rounding::kMinusInf): {
            if (!is_negative) {
                return quotient;
            } else {
                return quotient + 1;
            }
        }
        case (Rounding::kZero): {
            return quotient;
        }
        case (Rounding::kEven): {
            if (2 * remainder == divisor) {
                if (quotient & 1) {
                    return quotient + 1;
                } else {
                    return quotient;
                }

            } else if (2 * remainder > divisor) {
                return quotient + 1;
            } else {
                return quotient;
            }
        }
    }
}

std::string FixedPointNum::getDecimal() const noexcept {
    uint64_t num = num_;
    bool negative = false;
    if (isNegative()) {
        num = getTwosComplement().num_;
        negative = true;
    }

    uint64_t integral_part = num >> cnt_fraction_;
    uint64_t real_part = num & ((1ull << cnt_fraction_) - 1);

    uint64_t to_round = real_part * 1000;

    uint64_t quotient = to_round / (1ull << cnt_fraction_);

    uint64_t remainder = to_round % (1ull << cnt_fraction_);

    quotient = roundNumberAfterDiv(quotient, (1ull << cnt_fraction_), remainder,
                                   rounding_, negative);

    if (quotient == 1000) {
        integral_part++;
        quotient = 0;
    }

    std::string result;
    if (negative && !(integral_part == 0 && quotient == 0)) {
        result += '-';
    }

    result += std::to_string(integral_part) + '.';
    if (quotient < 10) {
        result += "00";
    } else if (quotient < 100) {
        result += "0";
    }
    result += std::to_string(quotient);

    return result;
}

std::ostream& operator<<(std::ostream& stream,
                         const FixedPointNum& num) noexcept {
    stream << num.getDecimal();
    return stream;
}

FixedPointNum FixedPointNum::operator+(
    const FixedPointNum& other) const noexcept {
    FixedPointNum result(num_, rounding_, cnt_integer_, cnt_fraction_);
    result.num_ += other.num_;
    result.normalize();
    return result;
}

FixedPointNum FixedPointNum::operator-(
    const FixedPointNum& other) const noexcept {
    FixedPointNum result(num_, rounding_, cnt_integer_, cnt_fraction_);
    result.num_ -= other.num_;
    result.normalize();
    return result;
}

FixedPointNum FixedPointNum::operator*(
    const FixedPointNum& other) const noexcept {
    FixedPointNum first_abs;
    FixedPointNum second_abs;

    bool is_res_negative = this->isNegative() ^ other.isNegative();

    if (this->isNegative()) {
        first_abs = this->getTwosComplement();
    } else {
        first_abs = *this;
    }

    if (other.isNegative()) {
        second_abs = other.getTwosComplement();
    } else {
        second_abs = other;
    }

    uint64_t raw_mult_res =
        static_cast<uint64_t>(first_abs.num_) * second_abs.num_;

    FixedPointNum result(
        roundNumber(raw_mult_res, cnt_fraction_, rounding_, is_res_negative) >>
            cnt_fraction_,
        rounding_, cnt_integer_, cnt_fraction_);
    result.normalize();
    return (is_res_negative ? result.getTwosComplement() : result);
}

std::expected<FixedPointNum, std::string> FixedPointNum::operator/(
    const FixedPointNum& other) const noexcept {
    if (other.num_ == 0) {
        return std::unexpected("div_by_zero");
    }
    FixedPointNum first_abs;
    FixedPointNum second_abs;

    bool is_res_negative = this->isNegative() ^ other.isNegative();

    if (this->isNegative()) {
        first_abs = this->getTwosComplement();
    } else {
        first_abs = *this;
    }

    if (other.isNegative()) {
        second_abs = other.getTwosComplement();
    } else {
        second_abs = other;
    }

    uint64_t quotient =
        (static_cast<uint64_t>(first_abs.num_) << cnt_fraction_) /
        second_abs.num_;
    uint64_t remainder =
        (static_cast<uint64_t>(first_abs.num_) << cnt_fraction_) %
        second_abs.num_;

    quotient = roundNumberAfterDiv(quotient, second_abs.num_, remainder,
                                   rounding_, is_res_negative);

    FixedPointNum result(quotient, rounding_, cnt_integer_, cnt_fraction_);
    result.normalize();
    return (is_res_negative ? result.getTwosComplement() : result);
}

FixedPointNum FixedPointNum::getTwosComplement() const noexcept {
    FixedPointNum result(num_, rounding_, cnt_integer_, cnt_fraction_);
    result.num_ = ~result.num_;
    result.num_ = result.num_ + 1;
    result.normalize();
    return result;
}

bool FixedPointNum::isNegative() const noexcept {
    return (num_ >> (cnt_fraction_ + cnt_integer_ - 1)) & 1;
}

void FixedPointNum::normalize() noexcept {
    num_ &= (1ull << (cnt_integer_ + cnt_fraction_)) - 1;
}
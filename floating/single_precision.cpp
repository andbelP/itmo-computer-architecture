#include "single_precision.hpp"

#include <algorithm>

bool SinglePrecision::isNan() const { return raw_exp == 255 && raw_mant != 0; }

bool SinglePrecision::isInf() const { return raw_exp == 255 && raw_mant == 0; }

std::string SinglePrecision::getNormalizedValue() const {
    if (raw_exp == 0 && raw_mant == 0) {
        if (sign) {
            return "-0x0.000000p+0";
        }
        return "0x0.000000p+0";
    }
    if (isNan()) {
        return "nan";
    }

    if (isInf()) {
        return sign ? "-inf" : "inf";
    }

    std::string result;
    if (sign) {
        result += "-0x";
    } else {
        result += "0x";
    }

    uint64_t mant_copy = raw_mant;
    if (raw_exp != 0) {
        mant_copy |= (1 << 23);
    }
    uint32_t guard{}, round{}, sticky{};

    int32_t new_exp;
    if (raw_exp != 0) {
        new_exp = static_cast<int32_t>(raw_exp) - 127;
    } else {
        new_exp = -126;
    }
    normalize_mant24(mant_copy, new_exp, guard, round, sticky);

    result += "1.";

    uint32_t frac = mant_copy & ((1 << 23) - 1);
    frac <<= 1;
    auto hx = toHex(frac);
    while (hx.length() < 6) {
        hx = "0" + hx;
    }
    result += hx;
    result += "p" + ((new_exp >= 0) ? ("+" + std::to_string(new_exp))
                                    : std::to_string(new_exp));
    return result;
}

std::string SinglePrecision::getHexValue() const {
    auto hx = toHex(num_);
    while (hx.length() < 8) {
        hx = "0" + hx;
    }
    return "0x" + hx;
}

void SinglePrecision::processExpMant() const {
    if (raw_exp == 0) {
        mant = raw_mant;
        exp = -126;
    } else {
        mant = (1ull << 23) | raw_mant;
        exp = static_cast<int32_t>(raw_exp) - 127;
    }
}

uint64_t SinglePrecision::round(uint64_t to_round, bool guard, bool round,
                                bool sticky, bool negative) const {
    bool incr = false;
    switch (rounding_) {
        case Rounding::kEven: {
            if (guard != 0) {
                if (round == 0 && sticky == 0) {
                    if (to_round % 2 == 1) {
                        incr = true;
                    }
                } else {
                    incr = true;
                }
            }
            break;
        }
        case Rounding::kMinusInf: {
            if (negative) {
                if (guard != 0 || round != 0 || sticky != 0) {
                    incr = true;
                }
            }
            break;
        }
        case Rounding::kPlusInf: {
            if (!negative) {
                if (guard != 0 || round != 0 || sticky != 0) {
                    incr = true;
                }
            }
            break;
        }
        case Rounding::kZero: {
            incr = false;
            break;
        }
    }
    if (incr) {
        return to_round + 1;
    }
    return to_round;
}

uint32_t SinglePrecision::returnZeroWithRounding(uint32_t guard, uint32_t round,
                                                 uint32_t sticky,
                                                 bool is_negative) const {
    switch (rounding_) {
        case Rounding::kEven:
        case Rounding::kZero:
            return is_negative ? 0x80000000 : 0;
        case Rounding::kPlusInf: {
            if (is_negative) {
                return 0x80000000;
            }
            if (round | sticky | guard) {
                return 0x00000001;
            }
            return 0;
        }
        case Rounding::kMinusInf: {
            if (!is_negative) {
                return 0x00000000;
            }
            if (round | sticky | guard) {
                return 0x80000001;
            }
            return 0x80000000;
        }
    }
}

std::unique_ptr<IFloatingPoing> SinglePrecision::operator+(
    const IFloatingPoing& other) const {
    const SinglePrecision& oth = dynamic_cast<const SinglePrecision&>(other);
    if (isNan()) {
        uint32_t res = num_ | (1 << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (oth.isNan()) {
        uint32_t res = oth.num_ | (1 << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (raw_exp == 0 && raw_mant == 0) {
        return std::make_unique<SinglePrecision>(oth);
    }
    if (oth.raw_exp == 0 && oth.raw_mant == 0) {
        return std::make_unique<SinglePrecision>(*this);
    }
    if (isInf() && oth.isInf()) {
        if (sign && !oth.sign || !sign && oth.sign) {
            return std::make_unique<SinglePrecision>(0x7F800001, rounding_);
        } else {
            return std::make_unique<SinglePrecision>(*this);
        }
    }
    if (isInf()) {
        return std::make_unique<SinglePrecision>(*this);
    }
    if (oth.isInf()) {
        return std::make_unique<SinglePrecision>(oth);
    }
    processExpMant();
    oth.processExpMant();

    auto max_exp = std::max(exp, oth.exp);

    uint32_t diff = std::abs(exp - oth.exp);

    auto greater_mant = (exp > oth.exp) ? mant : oth.mant;
    auto less_mant = (exp > oth.exp) ? oth.mant : mant;

    auto greater_exp = (exp > oth.exp) ? exp : oth.exp;
    auto less_exp = (exp > oth.exp) ? oth.exp : exp;

    auto greater_sign = (exp > oth.exp) ? sign : oth.sign;
    auto less_sign = (exp > oth.exp) ? oth.sign : sign;

    uint32_t rubbish;
    uint32_t guard{};
    uint32_t round{};
    uint32_t sticky{};

    if (diff >= 24) {
        if (diff == 24) {
            guard = (less_mant >> 23) & 1;
            round = (less_mant >> 22) & 1;
            sticky = (less_mant & ((1 << 22) - 1));
            if (sticky != 0) {
                sticky = 1;
            }
        } else if (diff == 25) {
            round = (less_mant >> 23) & 1;
            sticky = (less_mant & ((1 << 23) - 1));

            if (sticky != 0) {
                sticky = 1;
            }
        } else {
            if (less_mant != 0) {
                sticky = 1;
            }
        }
        less_mant = 0;
    } else {
        rubbish = less_mant & ((1 << diff) - 1);
        if (diff == 1) {
            guard = rubbish & 1;
        } else if (diff == 2) {
            guard = (rubbish & (1 << (diff - 1)));
            round = (rubbish & (1 << (diff - 2)));

            if (guard != 0) {
                guard = 1;
            }
            if (round != 0) {
                round = 1;
            }
        } else if (diff >= 3) {
            guard = (rubbish & (1 << (diff - 1)));
            round = (rubbish & (1 << (diff - 2)));
            sticky = (rubbish & ((1 << (diff - 2)) - 1));
            if (guard != 0) {
                guard = 1;
            }
            if (round != 0) {
                round = 1;
            }
            if (sticky != 0) {
                sticky = 1;
            }
        }
        less_mant = less_mant >> diff;
    }
    less_exp += diff;

    decltype(greater_sign) sum_sign;
    decltype(greater_exp) sum_exp = greater_exp;
    uint64_t sum_mant;

    greater_mant <<= 3;
    less_mant <<= 3;
    less_mant |= (guard << 2) | (round << 1) | sticky;

    if (greater_sign == less_sign) {
        sum_mant = greater_mant + less_mant;
        sum_sign = greater_sign;
    } else if (greater_sign > less_sign) {
        if (less_mant > greater_mant) {
            sum_mant = less_mant - greater_mant;
            sum_sign = 0;
        } else if (less_mant < greater_mant) {
            sum_mant = greater_mant - less_mant;
            sum_sign = 1;
        } else {
            sum_mant = 0;
            sum_sign = 0;
        }
    } else {
        if (less_mant > greater_mant) {
            sum_mant = less_mant - greater_mant;
            sum_sign = 1;
        } else if (less_mant < greater_mant) {
            sum_mant = greater_mant - less_mant;
            sum_sign = 0;
        } else {
            sum_mant = 0;
            sum_sign = 0;
        }
    }

    sticky = sum_mant & 1;
    sum_mant >>= 1;
    round = sum_mant & 1;
    sum_mant >>= 1;
    guard = sum_mant & 1;
    sum_mant >>= 1;

    normalize_mant24(sum_mant, sum_exp, guard, round, sticky);

    if (sum_mant == 0) {
        return std::make_unique<SinglePrecision>(
            returnZeroWithRounding(guard, round, sticky, sum_sign), rounding_);
    }

    if (sum_exp > 127) {
        switch (rounding_) {
            case Rounding::kEven: {
                return std::make_unique<SinglePrecision>(
                    (sum_sign << 31) | 0x7F800000, rounding_);
            }
            case Rounding::kMinusInf: {
                if (sum_sign) {
                    return std::make_unique<SinglePrecision>(0xFF800000,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F7FFFFF,
                                                             rounding_);
                }
            }
            case Rounding::kPlusInf: {
                if (sum_sign) {
                    return std::make_unique<SinglePrecision>(0xFF7FFFFF,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F800000,
                                                             rounding_);
                }
            }
            case Rounding::kZero: {
                return std::make_unique<SinglePrecision>(
                    0x7F7FFFFF | (sum_sign << 31), rounding_);
            }
        }
    }

    if (sum_exp < -126) {
        auto shift_right = -126 - sum_exp;
        if (shift_right > 24) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, sum_sign),
                rounding_);
        }
        for (int i = 0; i < shift_right; i++) {
            uint32_t old_guard = guard;
            uint32_t old_round = round;
            uint32_t old_sticky = sticky;
            guard = sum_mant & 1;
            round = old_guard;
            sticky = old_sticky | old_round;

            sum_mant >>= 1;

            sum_exp++;
        }

        sum_mant = (*this).round(sum_mant, guard, round, sticky, sum_sign);
        if (sum_mant == 0) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, sum_sign),
                rounding_);
        }
        if (sum_mant < (1 << 23)) {
            uint32_t to_ret = (sum_sign << 31) | (sum_mant & 0x7FFFFF);
            return std::make_unique<SinglePrecision>(to_ret, rounding_);
        }
        sum_exp += 127;
        sum_mant &= 0x7FFFFF;
        uint32_t to_ret =
            (sum_sign << 31) | (sum_exp << 23) | (sum_mant & 0x7FFFFF);
        return std::make_unique<SinglePrecision>(to_ret, rounding_);
    }

    sum_mant = (*this).round(sum_mant, guard, round, sticky, sum_sign);
    normalize_mant24(sum_mant, sum_exp, guard, round, sticky);

    sum_exp += 127;
    uint32_t to_ret =
        (sum_sign << 31) | (sum_exp << 23) | (sum_mant & 0x7FFFFF);
    return std::make_unique<SinglePrecision>(to_ret, rounding_);
}

std::unique_ptr<IFloatingPoing> SinglePrecision::operator-(
    const IFloatingPoing& other) const {
    SinglePrecision neg_other = dynamic_cast<const SinglePrecision&>(other);
    neg_other.sign = !neg_other.sign;
    return *this + neg_other;
}

std::unique_ptr<IFloatingPoing> SinglePrecision::operator*(
    const IFloatingPoing& other) const {
    const SinglePrecision& oth = dynamic_cast<const SinglePrecision&>(other);
    bool first_zero = (raw_exp == 0 && raw_mant == 0);
    bool oth_zero   = (oth.raw_exp == 0 && oth.raw_mant == 0);
    if (isNan()) {
        uint32_t res = num_ | (1u << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (oth.isNan()) {
        uint32_t res = oth.num_ | (1u << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (isInf() && oth.isInf()) {
        return std::make_unique<SinglePrecision>(0x7F800001, rounding_);
    }
    if ((isInf() && oth_zero) || (oth.isInf() && first_zero)) {
        return std::make_unique<SinglePrecision>(0x7F800001, rounding_);
    }
    if (isInf()) {
        uint32_t s = sign ^ oth.sign;
        return std::make_unique<SinglePrecision>((s << 31) | 0x7F800000,
                                                 rounding_);
    }
    if (oth.isInf()) {
        uint32_t s = sign ^ oth.sign;
        return std::make_unique<SinglePrecision>((s << 31) | 0x7F800000,
                                                 rounding_);
    }
    if (first_zero || oth_zero) {
        uint32_t res_sign = sign ^ oth.sign;
        return std::make_unique<SinglePrecision>(res_sign << 31, rounding_);
    }
    processExpMant();
    oth.processExpMant();

    auto f_sign = sign;
    auto f_exp = exp;
    uint64_t f_mant = mant;

    auto s_sign = oth.sign;
    auto s_exp = oth.exp;
    uint64_t s_mant = oth.mant;

    auto res_sign = f_sign ^ s_sign;
    auto res_exp = s_exp + f_exp;
    uint64_t res_mant = static_cast<uint64_t>(f_mant) * s_mant;

    if (res_mant & (1ull << 47)) {
        res_mant >>= 1;
        res_exp++;
    }
    uint64_t rubbish = res_mant & ((1 << 23) - 1);

    res_mant >>= 23;
    while (res_mant && !(res_mant & (1ull << 23))) {
        uint32_t new_bit = (rubbish >> 22) & 1;
        res_mant = (res_mant << 1) | new_bit;

        rubbish <<= 1;
        res_exp--;
    }

    uint32_t guard = rubbish & (1 << 22);
    uint32_t round = rubbish & (1 << 21);
    uint32_t sticky = rubbish & ((1 << 21) - 1);

    if (guard != 0) {
        guard = 1;
    }
    if (round != 0) {
        round = 1;
    }
    if (sticky != 0) {
        sticky = 1;
    }

    if (res_exp > 127) {
        switch (rounding_) {
            case Rounding::kEven: {
                return std::make_unique<SinglePrecision>(
                    (res_sign << 31) | 0x7F800000, rounding_);
            }
            case Rounding::kMinusInf: {
                if (res_sign) {
                    return std::make_unique<SinglePrecision>(0xFF800000,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F7FFFFF,
                                                             rounding_);
                }
            }
            case Rounding::kPlusInf: {
                if (res_sign) {
                    return std::make_unique<SinglePrecision>(0xFF7FFFFF,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F800000,
                                                             rounding_);
                }
            }
            case Rounding::kZero: {
                return std::make_unique<SinglePrecision>(
                    0x7F7FFFFF | (res_sign << 31), rounding_);
            }
        }
    }

    if (res_exp < -126) {
        auto shift_right = -126 - res_exp;
        if (shift_right > 24) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, res_sign),
                rounding_);
        }
        for (int i = 0; i < shift_right; i++) {
            uint32_t old_guard = guard;
            uint32_t old_round = round;
            uint32_t old_sticky = sticky;
            guard = res_mant & 1;
            round = old_guard;
            sticky = old_sticky | old_round;

            res_mant >>= 1;

            res_exp++;
        }

        res_mant = (*this).round(res_mant, guard, round, sticky, res_sign);
        if (res_mant == 0) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, res_sign),
                rounding_);
        }
        if (res_mant < (1 << 23)) {
            uint32_t to_ret = (res_sign << 31) | (res_mant & 0x7FFFFF);
            return std::make_unique<SinglePrecision>(to_ret, rounding_);
        }
        res_exp += 127;
        res_mant &= 0x7FFFFF;
        uint32_t to_ret =
            (res_sign << 31) | (res_exp << 23) | (res_mant & 0x7FFFFF);
        return std::make_unique<SinglePrecision>(to_ret, rounding_);
    }

    res_mant = (*this).round(res_mant, guard, round, sticky, res_sign);
    normalize_mant24(res_mant, res_exp, guard, round, sticky);
    res_exp += 127;
    uint32_t to_ret =
        (res_sign << 31) | (res_exp << 23) | (res_mant & 0x7FFFFF);
    return std::make_unique<SinglePrecision>(to_ret, rounding_);
}

std::unique_ptr<IFloatingPoing> SinglePrecision::operator/(
    const IFloatingPoing& other) const {
    const SinglePrecision& oth = dynamic_cast<const SinglePrecision&>(other);
    if (isNan()) {
        uint32_t res = num_ | (1 << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (oth.isNan()) {
        uint32_t res = oth.num_ | (1 << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (raw_exp == 0 && raw_mant == 0 && oth.raw_exp == 0 &&
        oth.raw_mant == 0) {
        return std::make_unique<SinglePrecision>(0x7FC00000, rounding_);
    }
    if (raw_exp == 0 && raw_mant == 0) {
        uint32_t s = (sign ^ oth.sign);
        return std::make_unique<SinglePrecision>(s << 31, rounding_);
    }
    if (oth.raw_exp == 0 && oth.raw_mant == 0) {
        uint32_t s = (sign ^ oth.sign);
        return std::make_unique<SinglePrecision>(s << 31 | 0x7F800000,
                                                 rounding_);
    }
    if (isInf() && oth.isInf()) {
        return std::make_unique<SinglePrecision>(0x7F800001, rounding_);
    }
    if (isInf()) {
        uint32_t s = (sign ^ oth.sign);
        return std::make_unique<SinglePrecision>(s << 31 | 0x7F800000,
                                                 rounding_);
    }
    if (oth.isInf()) {
        uint32_t s = sign ^ oth.sign;
        return std::make_unique<SinglePrecision>(s << 31, rounding_);
    }

    processExpMant();
    oth.processExpMant();

    auto f_sign = sign;
    auto f_exp = exp;
    uint64_t f_mant = mant;

    auto s_sign = oth.sign;
    auto s_exp = oth.exp;
    uint64_t s_mant = oth.mant;

    auto res_sign = f_sign ^ s_sign;
    auto res_exp = f_exp - s_exp;
    uint64_t res_mant = static_cast<uint64_t>(f_mant << 26) / s_mant;
    uint64_t remainder = static_cast<uint64_t>(f_mant << 26) % s_mant;

    while (res_mant && (res_mant < (1 << 26))) {
        remainder <<= 1;
        uint32_t bit = remainder / s_mant;
        remainder %= s_mant;

        res_mant = (res_mant << 1) | bit;
        res_exp--;
    }

    uint32_t sticky = (res_mant & 1) | (remainder != 0);
    res_mant >>= 1;
    uint32_t round = res_mant & 1;
    res_mant >>= 1;
    uint32_t guard = (res_mant & 1);
    res_mant >>= 1;
    normalize_mant24(res_mant, res_exp, guard, round, sticky);

    if (res_exp > 127) {
        switch (rounding_) {
            case Rounding::kEven: {
                return std::make_unique<SinglePrecision>(
                    (res_sign << 31) | 0x7F800000, rounding_);
            }
            case Rounding::kMinusInf: {
                if (res_sign) {
                    return std::make_unique<SinglePrecision>(0xFF800000,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F7FFFFF,
                                                             rounding_);
                }
            }
            case Rounding::kPlusInf: {
                if (res_sign) {
                    return std::make_unique<SinglePrecision>(0xFF7FFFFF,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F800000,
                                                             rounding_);
                }
            }
            case Rounding::kZero: {
                return std::make_unique<SinglePrecision>(
                    0x7F7FFFFF | (res_sign << 31), rounding_);
            }
        }
    }

    if (res_exp < -126) {
        auto shift_right = -126 - res_exp;
        if (shift_right > 24) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, res_sign),
                rounding_);
        }
        for (int i = 0; i < shift_right; i++) {
            uint32_t old_guard = guard;
            uint32_t old_round = round;
            uint32_t old_sticky = sticky;
            guard = res_mant & 1;
            round = old_guard;
            sticky = old_sticky | old_round;

            res_mant >>= 1;

            res_exp++;
        }

        res_mant = (*this).round(res_mant, guard, round, sticky, res_sign);
        if (res_mant == 0) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, res_sign),
                rounding_);
        }
        if (res_mant < (1 << 23)) {
            uint32_t to_ret = (res_sign << 31) | (res_mant & 0x7FFFFF);
            return std::make_unique<SinglePrecision>(to_ret, rounding_);
        }
        res_exp += 127;
        res_mant &= 0x7FFFFF;
        uint32_t to_ret =
            (res_sign << 31) | (res_exp << 23) | (res_mant & 0x7FFFFF);
        return std::make_unique<SinglePrecision>(to_ret, rounding_);
    }

    res_mant = (*this).round(res_mant, guard, round, sticky, res_sign);
    normalize_mant24(res_mant, res_exp, guard, round, sticky);
    res_exp += 127;
    uint32_t to_ret =
        (res_sign << 31) | (res_exp << 23) | (res_mant & 0x7FFFFF);
    return std::make_unique<SinglePrecision>(to_ret, rounding_);
}

std::unique_ptr<IFloatingPoing> SinglePrecision::mad(
    const IFloatingPoing& second, const IFloatingPoing& third) const {
    const SinglePrecision& oth = dynamic_cast<const SinglePrecision&>(second);
    const SinglePrecision& thd = dynamic_cast<const SinglePrecision&>(third);
    return *((*this) * oth) + thd;
}

std::unique_ptr<IFloatingPoing> SinglePrecision::fma(
    const IFloatingPoing& second, const IFloatingPoing& third) const {
    const SinglePrecision& sec = dynamic_cast<const SinglePrecision&>(second);
    const SinglePrecision& thd = dynamic_cast<const SinglePrecision&>(third);
    if (isNan()) {
        uint32_t res = num_ | (1 << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (sec.isNan()) {
        uint32_t res = sec.num_ | (1 << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (thd.isNan()) {
        uint32_t res = thd.num_ | (1 << 22);
        return std::make_unique<SinglePrecision>(res, rounding_);
    }
    if (raw_exp == 0 && raw_mant == 0 ||
        sec.raw_exp == 0 && sec.raw_mant == 0) {
        uint32_t res_sign = sign ^ sec.sign;
        return std::make_unique<SinglePrecision>(res_sign << 31, rounding_);
    }
    if (isInf() && sec.isInf()) {
        return std::make_unique<SinglePrecision>(0x7F800001, rounding_);
    }
    if (isInf()) {
        return std::make_unique<SinglePrecision>(*this);
    }
    if (sec.isInf()) {
        return std::make_unique<SinglePrecision>(sec);
    }
    if (thd.isInf()) {
        return std::make_unique<SinglePrecision>(thd);
    }
    processExpMant();
    sec.processExpMant();
    thd.processExpMant();

    auto f_sign = sign;
    auto f_exp = exp;
    uint64_t f_mant = mant;

    auto s_sign = sec.sign;
    auto s_exp = sec.exp;
    uint64_t s_mant = sec.mant;

    auto t_sign = thd.sign;
    auto t_exp = thd.exp;
    uint64_t t_mant = static_cast<uint64_t>(thd.mant) << 24;

    auto res_sign = f_sign ^ s_sign;
    auto res_exp = s_exp + f_exp;
    uint64_t res_mant = static_cast<uint64_t>(f_mant) * s_mant;

    if (res_mant & (1ull << 47)) {
        res_exp++;
    } else {
        res_mant <<= 1;
    }

    uint32_t guard{};
    uint32_t round{};
    uint32_t sticky{};

    uint32_t diff = std::abs(res_exp - t_exp);

    if (res_exp > t_exp) {
        if (diff >= 48) {
            if (diff == 48) {
                guard = (1ull << 47) & t_mant;
                round = (1ull << 46) & t_mant;
                sticky = (((1ull << 46) - 1) & t_mant) == 0 ? 0 : 1;
            } else if (diff == 49) {
                round = (1ull << 47) & t_mant;
                sticky = (((1ull << 47) - 1) & t_mant) == 0 ? 0 : 1;
            } else if (diff == 50) {
                sticky = t_mant == 0 ? 0 : 1;
            }
            t_mant = 0;
        } else {
            if (diff == 1) {
                guard = t_mant & 1;
                t_mant >>= 1;
            } else if (diff == 2) {
                guard = t_mant & 2;
                round = t_mant & 1;
                t_mant >>= 2;
            } else {
                uint64_t rubbish = t_mant & ((1ull << diff) - 1);
                t_mant >>= diff;
                guard = (1ull << (diff - 1)) & rubbish;
                round = (1ull << (diff - 2)) & rubbish;
                sticky = ((1ull << (diff - 3)) - 1) & rubbish;
            }
        }

        if (guard != 0) guard = 1;
        if (round != 0) round = 1;
        if (sticky != 0) sticky = 1;
        t_mant <<= 3;
        res_mant <<= 3;
        t_mant |= (guard << 2) | (round << 1) | sticky;
        t_exp = res_exp;
    } else {
        if (diff >= 48) {
            if (diff == 48) {
                guard = (1ull << 47) & res_mant;
                round = (1ull << 46) & res_mant;
                sticky = (((1ull << 46) - 1) & res_mant) == 0 ? 0 : 1;
            } else if (diff == 49) {
                round = (1ull << 47) & res_mant;
                sticky = (((1ull << 47) - 1) & res_mant) == 0 ? 0 : 1;
            } else {
                sticky = res_mant == 0 ? 0 : 1;
            }
            res_mant = 0;
        } else {
            if (diff == 1) {
                guard = res_mant & 1;
                res_mant >>= 1;
            } else if (diff == 2) {
                guard = res_mant & 2;
                round = res_mant & 1;
                res_mant >>= 2;
            } else {
                uint64_t rubbish = res_mant & ((1ull << diff) - 1);
                res_mant >>= diff;
                guard = (1ull << (diff - 1)) & rubbish;
                round = (1ull << (diff - 2)) & rubbish;
                sticky = ((1ull << (diff - 3)) - 1) & rubbish;
            }
        }
        if (guard != 0) guard = 1;
        if (round != 0) round = 1;
        if (sticky != 0) sticky = 1;

        res_mant <<= 3;
        t_mant <<= 3;
        res_mant |= (guard << 2) | (round << 1) | sticky;
        res_exp = t_exp;
    }

    if (res_sign == t_sign) {
        res_mant += t_mant;
    } else {
        if (res_mant >= t_mant) {
            res_mant -= t_mant;
        } else {
            res_mant = t_mant - res_mant;
            res_sign = (res_exp > t_exp) ? res_sign : t_sign;
        }
    }

    sticky = res_mant & 1;
    res_mant >>= 1;
    round = res_mant & 1;
    res_mant >>= 1;
    guard = res_mant & 1;
    res_mant >>= 1;

    normalize_mant48(res_mant, res_exp, guard, round, sticky);

    uint64_t rubbish = res_mant & ((1ull << 24) - 1);

    guard = (res_mant >> 23) & 1;
    round = (res_mant >> 22) & 1;
    sticky = ((rubbish & ((1ull << 22) - 1)) | sticky | guard | round) != 0;

    res_mant >>= 24;

    if (res_mant == 0) {
        return std::make_unique<SinglePrecision>(
            returnZeroWithRounding(guard, round, sticky, res_sign), rounding_);
    }

    if (res_exp > 127) {
        switch (rounding_) {
            case Rounding::kEven: {
                return std::make_unique<SinglePrecision>(
                    (res_sign << 31) | 0x7F800000, rounding_);
            }
            case Rounding::kMinusInf: {
                if (res_sign) {
                    return std::make_unique<SinglePrecision>(0xFF800000,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F7FFFFF,
                                                             rounding_);
                }
            }
            case Rounding::kPlusInf: {
                if (res_sign) {
                    return std::make_unique<SinglePrecision>(0xFF7FFFFF,
                                                             rounding_);
                } else {
                    return std::make_unique<SinglePrecision>(0x7F800000,
                                                             rounding_);
                }
            }
            case Rounding::kZero: {
                return std::make_unique<SinglePrecision>(
                    0x7F7FFFFF | (res_sign << 31), rounding_);
            }
        }
    }

    if (res_exp < -126) {
        auto shift_right = -126 - res_exp;
        if (shift_right > 24) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, res_sign),
                rounding_);
        }
        for (int i = 0; i < shift_right; i++) {
            uint32_t old_guard = guard;
            uint32_t old_round = round;
            uint32_t old_sticky = sticky;
            guard = res_mant & 1;
            round = old_guard;
            sticky = old_sticky | old_round;

            res_mant >>= 1;

            res_exp++;
        }

        res_mant = (*this).round(res_mant, guard, round, sticky, res_sign);
        if (res_mant == 0) {
            return std::make_unique<SinglePrecision>(
                returnZeroWithRounding(guard, round, sticky, res_sign),
                rounding_);
        }
        if (res_mant < (1 << 23)) {
            uint32_t to_ret = (res_sign << 31) | (res_mant & 0x7FFFFF);
            return std::make_unique<SinglePrecision>(to_ret, rounding_);
        }
        res_exp += 127;
        res_mant &= 0x7FFFFF;
        uint32_t to_ret =
            (res_sign << 31) | (res_exp << 23) | (res_mant & 0x7FFFFF);
        return std::make_unique<SinglePrecision>(to_ret, rounding_);
    }

    res_mant = (*this).round(res_mant, guard, round, sticky, res_sign);
    normalize_mant24(res_mant, res_exp, guard, round, sticky);

    res_exp += 127;
    uint32_t to_ret =
        (res_sign << 31) | (res_exp << 23) | (res_mant & 0x7FFFFF);
    return std::make_unique<SinglePrecision>(to_ret, rounding_);
}

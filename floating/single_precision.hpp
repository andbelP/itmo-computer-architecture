#pragma once

#include <cstdint>

#include "I_floating_point.hpp"
#include "to_hex.hpp"

class SinglePrecision : public IFloatingPoing {
    uint32_t num_{};
    bool sign;
    uint32_t raw_exp{};
    uint32_t raw_mant{};

    mutable int32_t exp{};
    mutable uint32_t mant{};

    void processExpMant() const;

   public:
    SinglePrecision(uint32_t num, Rounding rounding)
        : IFloatingPoing(rounding) {
        num_ = num;
        sign = (num_ >> 31) & 1;
        raw_exp = (num_ >> 23) & 0xFF;
        raw_mant = num_ & ((1ull << 23) - 1);
    }

    bool isNan() const;

    bool isInf() const;

    std::string getNormalizedValue() const override;

    std::string getHexValue() const override;

    uint32_t returnZeroWithRounding(uint32_t guard, uint32_t round,
                                    uint32_t sticky, bool is_negative) const;

    std::unique_ptr<IFloatingPoing> operator+(
        const IFloatingPoing& other) const override;
    std::unique_ptr<IFloatingPoing> operator-(
        const IFloatingPoing& other) const override;
    std::unique_ptr<IFloatingPoing> operator*(
        const IFloatingPoing& other) const override;
    std::unique_ptr<IFloatingPoing> operator/(
        const IFloatingPoing& other) const override;
    std::unique_ptr<IFloatingPoing> mad(
        const IFloatingPoing& second,
        const IFloatingPoing& third) const override;
    std::unique_ptr<IFloatingPoing> fma(
        const IFloatingPoing& second,
        const IFloatingPoing& third) const override;

    uint64_t round(uint64_t to_round, bool guard, bool round, bool sticky,
                   bool negative) const;
    void normalize_mant24(uint64_t& mant_ref, int32_t& exp_ref,
                          uint32_t& guard_ref, uint32_t& round_ref,
                          uint32_t& sticky_ref) const {
        while (mant_ref < (1 << 23) && mant_ref != 0) {
            mant_ref = (mant_ref << 1) | guard_ref;
            guard_ref = round_ref;
            round_ref = 0;
            exp_ref -= 1;
        }
        while (mant_ref >= (1 << 24) && mant_ref != 0) {
            auto old_guard = guard_ref;
            auto old_round = round_ref;
            auto old_sticky = sticky_ref;

            guard_ref = mant_ref & 1;
            round_ref = old_guard;
            sticky_ref = old_round | old_sticky;

            mant_ref >>= 1;
            exp_ref += 1;
        }
    }
    void normalize_mant48(uint64_t& mant_ref, int32_t& exp_ref,
                          uint32_t& guard_ref, uint32_t& round_ref,
                          uint32_t& sticky_ref) const {
        while (mant_ref < (1ull << 47) && mant_ref != 0) {
            mant_ref = (mant_ref << 1) | guard_ref;
            guard_ref = round_ref;
            round_ref = 0;
            exp_ref -= 1;
        }
        while (mant_ref >= (1ull << 48) && mant_ref != 0) {
            auto old_guard = guard_ref;
            auto old_round = round_ref;
            auto old_sticky = sticky_ref;

            guard_ref = mant_ref & 1;
            round_ref = old_guard;
            sticky_ref = old_round | old_sticky;

            mant_ref >>= 1;
            exp_ref += 1;
        }
    }
};
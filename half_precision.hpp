#pragma once

#include <cstdint>

#include "I_floating_point.hpp"
#include "to_hex.hpp"

class HalfPrecision : public IFloatingPoing {
    uint16_t num_{};
    bool sign;
    uint16_t raw_exp{};
    uint16_t raw_mant{};

    mutable int32_t exp{};
    mutable uint16_t mant{};

    void processExpMant() const;

   public:
    HalfPrecision(uint16_t num, Rounding rounding) : IFloatingPoing(rounding) {
        num_ = num;
        sign = (num_ >> 15) & 1;
        raw_exp = (num_ >> 10) & 0x1F;
        raw_mant = num_ & ((1u << 10) - 1);
    }

    bool isNan() const;

    bool isInf() const;

    std::string getNormalizedValue() const override;

    std::string getHexValue() const override;

    uint16_t returnZeroWithRounding(uint16_t guard, uint16_t round,
                                    uint16_t sticky, bool is_negative) const;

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

    uint32_t round(uint32_t to_round, bool guard, bool round, bool sticky,
                   bool negative) const;

    void normalize_mant11(uint32_t& mant_ref, int32_t& exp_ref,
                          uint16_t& guard_ref, uint16_t& round_ref,
                          uint16_t& sticky_ref) const {
        while (mant_ref < (1 << 10) && mant_ref != 0) {
            mant_ref = (mant_ref << 1) | guard_ref;
            guard_ref = round_ref;
            round_ref = 0;
            exp_ref -= 1;
        }

        while (mant_ref >= (1 << 11) && mant_ref != 0) {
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

    void normalize_mant22(uint32_t& mant_ref, int32_t& exp_ref,
                          uint16_t& guard_ref, uint16_t& round_ref,
                          uint16_t& sticky_ref) const {
        while (mant_ref < (1 << 21) && mant_ref != 0) {
            mant_ref = (mant_ref << 1) | guard_ref;
            guard_ref = round_ref;
            round_ref = 0;
            exp_ref -= 1;
        }

        while (mant_ref >= (1 << 22) && mant_ref != 0) {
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
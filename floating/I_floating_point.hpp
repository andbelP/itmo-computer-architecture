#pragma once
#include <memory>
#include <string>

enum class Format { kHalf, kSingle, kE5M2, kE4M3FN, kE2M1 };

enum class Rounding { kZero, kEven, kPlusInf, kMinusInf };

enum class Operation2 { kPlus, kMinus, kMult, kDiv };
enum class Operation3 { kMAD, kFMA };

class IFloatingPoing {
   protected:
    Rounding rounding_;

   public:
    IFloatingPoing(Rounding rounding) : rounding_(rounding) {}
    virtual std::string getNormalizedValue() const = 0;
    virtual std::string getHexValue() const = 0;
    virtual ~IFloatingPoing() {};

    virtual std::unique_ptr<IFloatingPoing> operator+(
        const IFloatingPoing& other) const {
        return {};
    };
    virtual std::unique_ptr<IFloatingPoing> operator-(
        const IFloatingPoing& other) const {
        return {};
    };
    virtual std::unique_ptr<IFloatingPoing> operator*(
        const IFloatingPoing& other) const {
        return {};
    };
    virtual std::unique_ptr<IFloatingPoing> operator/(
        const IFloatingPoing& other) const {
        return {};
    };

    virtual std::unique_ptr<IFloatingPoing> fma(
        const IFloatingPoing& second, const IFloatingPoing& third) const {
        return {};
    };
    virtual std::unique_ptr<IFloatingPoing> mad(
        const IFloatingPoing& second, const IFloatingPoing& third) const {
        return {};
    }
};
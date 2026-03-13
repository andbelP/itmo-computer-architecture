#pragma once

#include <expected>
#include <memory>

#include "I_floating_point.hpp"
#include "e2m1.hpp"
#include "e4m3fn.hpp"
#include "e5m2.hpp"
#include "half_precision.hpp"
#include "single_precision.hpp"

class FloatsFabric {
   public:
    std::expected<std::unique_ptr<IFloatingPoing>, std::string> createFloat(
        Format fmt, uint32_t num, Rounding rounding) {
        switch (fmt) {
            case (Format::kSingle): {
                return std::make_unique<SinglePrecision>(num, rounding);
            }
            case (Format::kHalf): {
                return std::make_unique<HalfPrecision>(num, rounding);
            }
            case (Format::kE2M1): {
                return std::make_unique<E2M1>(num, rounding);
            }
            case (Format::kE4M3FN): {
                return std::make_unique<E4M3FN>(num, rounding);
            }
            case (Format::kE5M2): {
                return std::make_unique<E5M2>(num, rounding);
            }
            default: {
                return std::unexpected("unexpected format");
            }
        }
    }
};
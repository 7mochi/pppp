// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/decimal.h"
#include "pppp/utils/math/uint128.h"

namespace pppp { namespace utils {
    namespace internal {
        inline Uint128 power10(int power) {
            Uint128 result = u128_from(1);
            for (int i = 0; i < power; i++) result = u128_mul(result, 10);
            return result;
        }

        // this rounding is purposefully performed on `decimal` to ensure that the resulting value is the
        // closest possible floating-point number to actual real-world base-10 decimals, as that is the most
        // common usage of precision.
        inline Decimal round_to(const Decimal& value, const Decimal& precision) {
            const pppp_uint64 step = precision.mantissa.lo;
            const Uint128 numerator = u128_mul(value.mantissa, power10(precision.scale).lo);
            const Uint128 denominator = u128_mul(power10(value.scale), step);

            Uint128 quotient;
            Uint128 remainder;
            u128_divmod(numerator, denominator, &quotient, &remainder);

            const int half = u128_cmp(u128_shl1(remainder), denominator);
            if (half > 0 || (half == 0 && u128_is_odd(quotient))) quotient = u128_add(quotient, u128_from(1));

            Decimal result;
            result.mantissa = u128_mul(quotient, step);
            result.scale = precision.scale;
            result.negative = value.negative;
            return result;
        }

        inline bool round_to_precision(double value, double precision, double& out) {
            Decimal number;
            Decimal step;

            if (!var_dec_from_r8(precision, &step) || !var_dec_from_r8(value, &number)) return false;
            if (step.scale > 19) return false;

            out = var_r8_from_dec(round_to(number, step));

            return true;
        }

        inline bool round_to_precision(float value, float precision, float& out) {
            Decimal number;
            Decimal step;

            if (!var_dec_from_r4(precision, &step) || !var_dec_from_r4(value, &number)) return false;
            if (step.scale > 19) return false;

            out = var_r4_from_dec(round_to(number, step));

            return true;
        }

        template <typename T>
        bool set_value_of(T& target, T value, T min_value, T max_value, T precision) {
            T rounded;

            if (!round_to_precision(clamp(value, min_value, max_value), precision, rounded)) return false;
            target = clamp(rounded, min_value, max_value);

            return true;
        }
    } // namespace internal

    template <typename T>
    bool clamp_and_round(T& target, T value, T min_value, T max_value, T precision) {
        return internal::set_value_of(target, value, min_value, max_value, precision);
    }
}} // namespace pppp::utils

// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h"
#include "pppp/utils/math/uint128.h"

#include <cstdlib>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>

namespace pppp { namespace utils {
    namespace internal {
        inline pppp_uint64 decimal15_scaled(double x, bool* negative) {
            std::ostringstream out;
            out.imbue(std::locale::classic());
            out << std::setprecision(15) << x;
            const std::string text = out.str();

            *negative = false;
            const char* s = text.c_str();
            if (*s == '-') {
                *negative = true;
                s++;
            }

            pppp_uint64 value = 0;
            int frac_digits = 0;
            bool in_frac = false;
            int exp10 = 0;

            for (; *s; s++) {
                if (*s == '.') {
                    in_frac = true;
                    continue;
                }
                if (*s == 'e' || *s == 'E') {
                    exp10 = std::atoi(s + 1);
                    break;
                }
                value = value * 10 + static_cast<pppp_uint64>(*s - '0');
                if (in_frac) frac_digits++;
            }

            int shift = 14 - frac_digits + exp10;
            while (shift > 0) {
                value *= 10;
                shift--;
            }
            while (shift < 0) {
                value /= 10;
                shift++;
            }

            return value;
        }
    } // namespace internal

    inline int calculate_difficulty_peppy_stars(double drain_rate, double overall_difficulty,
                                                double circle_size, int object_count, int drain_length) {
        // WARNING: DO NOT TOUCH IF YOU DO NOT KNOW WHAT YOU ARE DOING
        //
        // It so happens that in stable, due to .NET Framework internals, float math would be performed
        // using x87 registers and opcodes.
        // .NET (Core) however uses SSE instructions on 32- and 64-bit words.
        // x87 registers are _80 bits_ wide. Which is notably wider than _both_ float and double.
        // Therefore, on a significant number of beatmaps, the rounding would not produce correct values.
        //
        // Thus, to crudely - but, seemingly *mostly* accurately, after checking across all ranked maps -
        // emulate this, use `decimal`, which is slow, but has bigger precision than `double`. At the time
        // of writing, there is _one_ ranked exception to this - namely
        // https://osu.ppy.sh/beatmapsets/1156087#osu/2625853 - but it is considered an "acceptable
        // casualty", since in that case scores aren't inflated by _that_ much compared to others.

        const pppp_uint64 SCALE = static_cast<pppp_uint64>(100000) * static_cast<pppp_uint64>(1000000000);

        pppp_uint64 ratio_num, ratio_den;
        if (drain_length == 0) {
            ratio_num = 16;
            ratio_den = 1;
        } else if (drain_length < 0) {
            ratio_num = 0;
            ratio_den = 1;
        } else {
            ratio_num = static_cast<pppp_uint64>(object_count) * 8;
            ratio_den = static_cast<pppp_uint64>(drain_length);
            if (ratio_num > 16 * ratio_den) {
                ratio_num = 16;
                ratio_den = 1;
            }
        }

        // Notably, THE `double` CASTS BELOW ARE IMPORTANT AND MUST REMAIN.
        // Their goal is to trick the compiler / runtime into NOT promoting from single-precision float,
        // as doing so would prompt it to attempt to "silently" fix the single-precision values when
        // converting to decimal, which is NOT what the x87 FPU does.

        double values[3] = {drain_rate, overall_difficulty, circle_size};
        Uint128 positive = internal::u128_from(0), negative = internal::u128_from(0);
        for (int i = 0; i < 3; i++) {
            bool neg = false;
            pppp_uint64 magnitude = internal::decimal15_scaled(values[i], &neg);
            if (neg) negative = internal::u128_add(negative, internal::u128_from(magnitude));
            else positive = internal::u128_add(positive, internal::u128_from(magnitude));
        }

        Uint128 a = internal::u128_add(internal::u128_mul(positive, ratio_den),
                                       internal::u128_mul64(ratio_num, SCALE));
        Uint128 b = internal::u128_mul(negative, ratio_den);
        if (internal::u128_cmp(b, a) > 0) return 0;
        Uint128 num = internal::u128_mul(internal::u128_sub(a, b), 5);
        Uint128 den = internal::u128_mul(internal::u128_mul64(SCALE, ratio_den), 38);
        Uint128 q, rem;
        internal::u128_divmod(num, den, &q, &rem);

        Uint128 twice_rem = internal::u128_shl1(rem);
        int cmp = internal::u128_cmp(twice_rem, den);
        if (cmp > 0 || (cmp == 0 && internal::u128_is_odd(q)))
            q = internal::u128_add(q, internal::u128_from(1));
        return static_cast<int>(q.lo);
    }

}} // namespace pppp::utils

#pragma once

#include "pppp/config.h"

#include <climits>

namespace pppp { namespace utils {
    /// The seeded `.NET` pseudo-random generator the game reaches for when a mod or a difficulty
    /// setting seeds a random: the algorithm of
    /// https://github.com/dotnet/runtime/blob/5535e31a712343a63f5d7d796cd874e563e5ac14/src/libraries/System.Private.CoreLib/src/System/Random.cs#L13,
    /// reproduced bit for bit. A seeded draw here has to land on the same value the game produced,
    /// because one wrong value moves every later draw and rearranges a beatmap's hit objects.
    ///
    /// The sequence comes from a subtractive generator, called `CompatPrng` in the framework and
    /// seeded through
    /// https://github.com/dotnet/runtime/blob/15872212c29cecc8d82da4548c3060f2614665f7/src/libraries/System.Private.CoreLib/src/System/Random.CompatImpl.cs#L256:
    /// the seed primes a 56-entry array off the golden-ratio constant, and the array is then wrung
    /// out four times over before the first draw.
    class DotNetRandom {
    public:
        /// Seeds the generator's 56-entry state array.
        /// @param seed The seed.
        explicit DotNetRandom(int seed)
            : inext(0),
              inextp(21) {
            for (int i = 0; i < 56; i++) seed_array[i] = 0;

            int subtraction = (seed == INT_MIN) ? INT_MAX : (seed < 0 ? -seed : seed);
            int mj = MSEED - subtraction;
            seed_array[55] = mj;
            int mk = 1;
            int ii = 0;
            for (int i = 1; i < 55; i++) {
                if ((ii += 21) >= 55) ii -= 55;
                seed_array[ii] = mk;
                mk = mj - mk;
                if (mk < 0) mk += MBIG;
                mj = seed_array[ii];
            }
            for (int k = 1; k < 5; k++) {
                for (int i = 1; i < 56; i++) {
                    int n = i + 30;
                    if (n >= 55) n -= 55;
                    seed_array[i] -= seed_array[1 + n];
                    if (seed_array[i] < 0) seed_array[i] += MBIG;
                }
            }
        }

        /// Draws a value in `[0, 1)`.
        /// @returns The random value.
        double sample() { return internal_sample() * (1.0 / MBIG); }

        /// Draws a value in `[0, MBIG)`.
        /// @returns The random value.
        int next() { return internal_sample(); }

        /// Draws a value in `[0, max_value)`.
        /// @param max_value The exclusive upper bound.
        /// @returns The random value.
        int next(int max_value) { return static_cast<int>(sample() * max_value); }

        /// Draws a value in `[min_value, max_value)`.
        /// @param min_value The inclusive lower bound.
        /// @param max_value The exclusive upper bound.
        /// @returns The random value.
        int next(int min_value, int max_value) {
            pppp_int64 range = static_cast<pppp_int64>(max_value) - min_value;
            if (range <= INT_MAX) return static_cast<int>(sample() * static_cast<double>(range)) + min_value;
            return static_cast<int>(
                static_cast<pppp_int64>(sample_for_large_range() * static_cast<double>(range)) + min_value);
        }

        /// Draws a value in `[0, 1)`.
        /// @returns The random value.
        double next_double() { return sample(); }

    private:
        /// The upper bound of the internal sample.
        static const int MBIG = INT_MAX;
        /// The constant the seed array's derivation starts from.
        static const int MSEED = 161803398;

        int seed_array[56];
        int inext;
        int inextp;

        /// Draws the next value of the raw sequence, a value in `[1, MBIG)`.
        /// @returns The random value.
        int internal_sample() {
            int loc_inext = inext;
            int loc_inextp = inextp;

            if (++loc_inext >= 56) loc_inext = 1;
            if (++loc_inextp >= 56) loc_inextp = 1;

            int ret = seed_array[loc_inext] - seed_array[loc_inextp];
            if (ret == MBIG) ret--;
            if (ret < 0) ret += MBIG;

            seed_array[loc_inext] = ret;
            inext = loc_inext;
            inextp = loc_inextp;
            return ret;
        }

        double sample_for_large_range() {
            int result = internal_sample();
            bool negative = internal_sample() % 2 == 0;
            if (negative) result = -result;
            double d = result;
            d += INT_MAX - 1;
            d /= 2u * (unsigned)INT_MAX - 1;
            return d;
        }
    };

}} // namespace pppp::utils

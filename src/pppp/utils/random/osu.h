// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

namespace pppp { namespace utils {
    namespace internal {
        const unsigned MASK32 = 0xFFFFFFFFu;
        const unsigned INT_MASK = 0x7FFFFFFFu;
        const double INT_TO_REAL = 1.0 / (2147483647 + 1.0);
    } // namespace internal

    /// A PRNG specified in http://heliosphan.org/fastrandom.html.
    /// Should only be used to match legacy behaviour. See RNG for a newer alternative.
    /// @remarks Known in osu-stable code as `FastRandom`.
    class LegacyRandom {
    public:
        explicit LegacyRandom(int seed)
            : x(static_cast<unsigned>(seed) & internal::MASK32),
              y(842502087u),
              z(3579807591u),
              w(273326509u),
              bit_buffer(0),
              bit_index(32) {}

        /// Generates a random unsigned integer within the range [0, 4294967295).
        /// @returns The random value.
        unsigned next_uint() {
            unsigned t = (x ^ ((x << 11) & internal::MASK32)) & internal::MASK32;
            x = y;
            y = z;
            z = w;
            w = (w ^ (w >> 19) ^ t ^ (t >> 8)) & internal::MASK32;
            return w;
        }

        /// Generates a random integer value within the range [0, 2147483647).
        /// @returns The random value.
        int next() { return static_cast<int>(internal::INT_MASK & next_uint()); }

        /// Generates a random integer value within the range [0, `upper_bound`).
        /// @param upper_bound The upper bound.
        /// @returns The random value.
        int next(int upper_bound) { return static_cast<int>(next_double() * upper_bound); }

        /// Generates a random integer value within the range [`lower_bound`, `upper_bound`).
        /// @param lower_bound The lower bound of the range.
        /// @param upper_bound The upper bound of the range.
        /// @returns The random value.
        int next(int lower_bound, int upper_bound) {
            return static_cast<int>(lower_bound + next_double() * (upper_bound - lower_bound));
        }

        /// Generates a random integer value within the range [`lower_bound`, `upper_bound`).
        /// @param lower_bound The lower bound of the range.
        /// @param upper_bound The upper bound of the range.
        /// @returns The random value.
        int next(double lower_bound, double upper_bound) {
            return static_cast<int>(lower_bound + next_double() * (upper_bound - lower_bound));
        }

        /// Generates a random double value within the range [0, 1).
        /// @returns The random value.
        double next_double() { return internal::INT_TO_REAL * next(); }

        /// Generates a reandom boolean value. Cached such that a random value is only generated once
        /// in every 32 calls.
        /// @returns The random value.
        bool next_bool() {
            if (bit_index == 32) {
                bit_buffer = next_uint();
                bit_index = 1;
                return (bit_buffer & 1) == 1;
            }

            bit_index++;
            bit_buffer >>= 1;
            return (bit_buffer & 1) == 1;
        }

    private:
        unsigned x;
        unsigned y;
        unsigned z;
        unsigned w;
        unsigned bit_buffer;
        int bit_index;
    };

}} // namespace pppp::utils

// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "nonstd/optional.hpp"
#include "nonstd/string_view.hpp"
#include "pppp/utils/csharp/parse.h"
#include "pppp/utils/math/decimal_conversion.h"

#include <cmath>
#include <limits>

namespace pppp { namespace utils {
    inline const char* parse_osu_int(const char* p, const char* end, pppp_int64& out) {
        const char* first = skip_numeric_space(p, end);
        const char* q = parse_i64(first, end, out);
        const pppp_int64 limit = static_cast<pppp_int64>((std::numeric_limits<int>::max)());
        if (q == first || out < -limit || out > limit) return p;

        return skip_numeric_space(q, end);
    }

    inline const char* parse_osu_double(const char* p, const char* end, double& out,
                                        double limit = (std::numeric_limits<int>::max)()) {
        const char* first = skip_numeric_space(p, end);
        const char* q = bounded_double(first, end, out);
        // one absolute-value bound rejects infinities and NaN
        if (q == first || !(std::fabs(out) <= limit)) return p;

        return skip_numeric_space(q, end);
    }

    inline const char* parse_osu_float(const char* p, const char* end, float& out,
                                       float limit = static_cast<float>((std::numeric_limits<int>::max)())) {
        const char* first = skip_numeric_space(p, end);
        if (first < end && *first == '+') {
            ++first;
            if (first < end && (*first == '+' || *first == '-')) return p;
        }
        DecimalNumber number;
        const char* q = scan_decimal(first, end, number);
        if (q == first || !decimal_to_float(number, out)) return p;
        if (!(std::fabs(out) <= limit)) return p;

        return skip_numeric_space(q, end);
    }

    namespace internal {
        inline bool consumed_field_value(nonstd::string_view input, const char* next) {
            if (next == input.data()) return false;
            const char* end = input.data() + input.size();
            while (next < end && (*next == ' ' || *next == '\t')) ++next;

            return next == end;
        }

        // decode to float32, the public field is double
        inline nonstd::optional<double> parse_float_value(nonstd::string_view input) {
            if (input.empty()) return nonstd::optional<double>();
            float value;
            if (!consumed_field_value(input,
                                      parse_osu_float(input.data(), input.data() + input.size(), value)))
                return nonstd::optional<double>();

            return nonstd::optional<double>(value);
        }

        inline nonstd::optional<double> parse_double_value(nonstd::string_view input) {
            if (input.empty()) return nonstd::optional<double>();
            double value;
            if (!consumed_field_value(input, parse_double(input.data(), input.data() + input.size(), value)))
                return nonstd::optional<double>();

            const double limit = static_cast<double>((std::numeric_limits<int>::max)());
            if (value < -limit || value > limit) return nonstd::optional<double>();

            return nonstd::optional<double>(value);
        }
    } // namespace internal

    inline nonstd::optional<pppp_int64> parse_field_integer(nonstd::string_view input) {
        if (input.empty()) return nonstd::optional<pppp_int64>();
        pppp_int64 value;
        if (!internal::consumed_field_value(input,
                                            parse_osu_int(input.data(), input.data() + input.size(), value)))
            return nonstd::optional<pppp_int64>();

        return nonstd::optional<pppp_int64>(value);
    }

    inline nonstd::optional<double> parse_field_float(nonstd::string_view input) {
        return parse_grouped_value<internal::parse_float_value>(input);
    }

    inline nonstd::optional<double> parse_field_double(nonstd::string_view input) {
        return parse_grouped_value<internal::parse_double_value>(input);
    }

    // .NET Enum.Parse accepts names, comma-separated combinations and the int32
    // range; the lookup maps each name to its value
    template <typename Lookup>
    inline nonstd::optional<int> parse_legacy_enum(nonstd::string_view input, const Lookup& names) {
        const char* p = skip_numeric_space(input.data(), input.data() + input.size());
        const char* end = input.data() + input.size();
        while (end > p && skip_numeric_space(end - 1, end) == end) --end;
        pppp_int64 number;
        const char* q = parse_i64(p, end, number);
        if (q != p && q == end && number >= (std::numeric_limits<int>::min)() &&
            number <= (std::numeric_limits<int>::max)())
            return nonstd::optional<int>(static_cast<int>(number));

        int value = 0;
        do {
            const char* comma = p;
            while (comma < end && *comma != ',') ++comma;
            const char* part_end = comma;
            while (part_end > p && skip_numeric_space(part_end - 1, part_end) == part_end) --part_end;

            const int* named = names.find(nonstd::string_view(p, static_cast<size_t>(part_end - p)));
            if (!named) return nonstd::optional<int>();

            value |= *named;
            if (comma == end) return nonstd::optional<int>(value);

            p = skip_numeric_space(comma + 1, end);
        } while (p < end);

        return nonstd::optional<int>();
    }
}} // namespace pppp::utils

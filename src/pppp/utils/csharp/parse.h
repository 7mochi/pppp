#pragma once

#include "nonstd/optional.hpp"
#include "nonstd/string_view.hpp"
#include "pppp/config.h"
#include "pppp/utils/math/decimal_conversion.h"

#include <cstring>
#include <limits>

namespace pppp { namespace utils {
    inline int parse_bool(const char* text, bool* out) {
        if (text == 0 || out == 0) return -1;
        if (!std::strcmp(text, "1") || !std::strcmp(text, "true") || !std::strcmp(text, "True")) {
            *out = true;
            return 0;
        }
        if (!std::strcmp(text, "0") || !std::strcmp(text, "false") || !std::strcmp(text, "False")) {
            *out = false;
            return 0;
        }
        return -1;
    }

    inline const char* parse_u64(const char* p, const char* end, pppp_uint64& out) {
        const char* start = p;
        // nine decimal digits fit in 32 bits, no overflow check
        unsigned small = 0;
        while (p < end && p - start < 9 && is_digit(*p)) {
            small = small * 10 + static_cast<unsigned>(*p - '0');
            ++p;
        }
        if (p == start) return start;
        if (p == end || !is_digit(*p)) {
            out = small;
            return p;
        }
        pppp_uint64 v = small;
        const pppp_uint64 max = (std::numeric_limits<pppp_uint64>::max)();
        while (p < end && is_digit(*p)) {
            const pppp_uint64 digit = static_cast<unsigned>(*p - '0');
            if (v > max / 10 || (v == max / 10 && digit > max % 10)) {
                do {
                    ++p;
                } while (p < end && is_digit(*p));
                out = max;
                return p;
            }
            v = v * 10 + digit;
            ++p;
        }
        out = v;
        return p;
    }

    inline const char* parse_i64(const char* p, const char* end, pppp_int64& out) {
        const char* start = p;
        bool neg = false;
        if (p < end && (*p == '-' || *p == '+')) {
            neg = *p == '-';
            ++p;
        }
        pppp_uint64 mag;
        const char* q = parse_u64(p, end, mag);
        if (q == p) return start;
        // only representable magnitudes, negating INT64_MIN is undefined
        const pppp_uint64 max_positive = static_cast<pppp_uint64>((std::numeric_limits<pppp_int64>::max)());
        if (neg)
            out = mag >= max_positive + 1 ? (std::numeric_limits<pppp_int64>::min)()
                                          : -static_cast<pppp_int64>(mag);
        else
            out =
                mag > max_positive ? (std::numeric_limits<pppp_int64>::max)() : static_cast<pppp_int64>(mag);
        return q;
    }

    // fast_float-compatible conversion of a decimal at p, after an optional '+'
    // handled by the callers, underflow rounds to signed zero, overflow is
    // rejected
    inline const char* bounded_double(const char* start, const char* end, double& value) {
        const char* p = start;
        while (p < end && (*p == ' ' || *p == '\t')) ++p;
        if (p < end && *p == '+') {
            ++p;
            if (p < end && (*p == '+' || *p == '-')) return start;
        }
        DecimalNumber number;
        const char* q = scan_decimal(p, end, number);
        if (q == p) return start;
        return decimal_to_double(number, value) ? q : start;
    }

    inline const char* parse_double(const char* p, const char* end, double& out) {
        const char* q = bounded_double(p, end, out);
        return q != p && out == out && out <= (std::numeric_limits<double>::max)() &&
                       out >= -(std::numeric_limits<double>::max)()
                   ? q
                   : p;
    }

    inline bool is_numeric_space(char c) { return c == ' ' || (static_cast<unsigned char>(c) - 9u <= 4u); }

    inline const char* skip_numeric_space(const char* p, const char* end) {
        // the reference peeks *p before the bounds check on its padded buffer, this
        // port is bounded and both agree at end because a padding zero is not a space
        while (p < end && is_numeric_space(*p)) ++p;
        return p;
    }

    // input without the ',' group separators .NET AllowThousands accepts, any
    // number after the first digit, the result has readable zero bytes the
    // numeric parsers need, values over MAX_GROUPED_LENGTH bytes pass through
    // with their commas and fail
    const size_t MAX_GROUPED_LENGTH = 128;
    struct UngroupBuffer {
        char data[2 * MAX_GROUPED_LENGTH];
    };

    inline nonstd::string_view without_group_separators(nonstd::string_view input, UngroupBuffer& buffer) {
        if (input.find(',') == nonstd::string_view::npos || input.size() > MAX_GROUPED_LENGTH) return input;
        size_t length = 0;
        bool digits = false, integer_part = true;
        for (size_t i = 0; i < input.size(); ++i) {
            const char c = input[i];
            if (is_digit(c)) digits = true;
            else if (c == '.' || c == 'e' || c == 'E') integer_part = false;
            else if (c == ',' && digits && integer_part) continue;
            buffer.data[length++] = c;
        }
        std::memset(buffer.data + length, 0, sizeof(buffer.data) - length);
        return nonstd::string_view(buffer.data, length);
    }

    // .NET accepts group separators in float and double fields; only a value
    // that fails without them pays to be ungrouped
    template <nonstd::optional<double> (*ParseValue)(nonstd::string_view)>
    inline nonstd::optional<double> parse_grouped_value(nonstd::string_view input) {
        const nonstd::optional<double> value = ParseValue(input);
        if (value.has_value()) return value;
        UngroupBuffer buffer;
        const nonstd::string_view ungrouped = without_group_separators(input, buffer);
        return ungrouped.data() == input.data() ? nonstd::optional<double>() : ParseValue(ungrouped);
    }
}} // namespace pppp::utils

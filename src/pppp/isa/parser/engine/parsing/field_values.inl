const size_t MAX_GROUPED_LENGTH = 128;
struct UngroupBuffer {
    char data[2 * MAX_GROUPED_LENGTH];
};

inline bool consumed_field_value(nonstd::string_view input, const char* next) {
    if (next == input.data()) return false;
    const char* end = input.data() + input.size();
    while (next < end && (*next == ' ' || *next == '\t')) ++next;
    return next == end;
}

inline nonstd::optional<pppp_int64> parse_field_integer(nonstd::string_view input) {
    if (input.empty()) return nonstd::optional<pppp_int64>();
    pppp_int64 value;
    if (!consumed_field_value(input, parse_osu_int(input.data(), input.data() + input.size(), value)))
        return nonstd::optional<pppp_int64>();
    return nonstd::optional<pppp_int64>(value);
}

// input without the ',' group separators .NET AllowThousands accepts, any
// number after the first digit, the result has readable zero bytes the
// numeric parsers need, values over kMaxGroupedLength bytes pass through
// with their commas and fail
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

// decode to float32, the public field is double
inline nonstd::optional<double> parse_float_value(nonstd::string_view input) {
    if (input.empty()) return nonstd::optional<double>();
    float value;
    if (!consumed_field_value(input, parse_osu_float(input.data(), input.data() + input.size(), value)))
        return nonstd::optional<double>();
    return nonstd::optional<double>(value);
}

inline nonstd::optional<double> parse_double_value(nonstd::string_view input) {
    if (input.empty()) return nonstd::optional<double>();
    double value;
    if (!consumed_field_value(input, parse_double(input.data(), input.data() + input.size(), value)) ||
        value < -INT32_MAX_VALUE || value > INT32_MAX_VALUE) {
        return nonstd::optional<double>();
    }
    return nonstd::optional<double>(value);
}

// both clients' .NET parsers accept group separators in float and double
// fields, maps almost never use them, only a value that fails without them
// is ungrouped
template <nonstd::optional<double> (*ParseValue)(nonstd::string_view)>
inline nonstd::optional<double> parse_grouped_value(nonstd::string_view input) {
    const nonstd::optional<double> value = ParseValue(input);
    if (value.has_value()) return value;
    UngroupBuffer buffer;
    const nonstd::string_view ungrouped = without_group_separators(input, buffer);
    return ungrouped.data() == input.data() ? nonstd::optional<double>() : ParseValue(ungrouped);
}

inline nonstd::optional<double> parse_field_float(nonstd::string_view input) {
    return parse_grouped_value<parse_float_value>(input);
}

inline nonstd::optional<double> parse_field_double(nonstd::string_view input) {
    return parse_grouped_value<parse_double_value>(input);
}

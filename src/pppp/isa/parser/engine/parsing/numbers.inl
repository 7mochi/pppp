inline bool is_digit(char c) { return static_cast<unsigned char>(c - '0') <= 9; }

const pppp_int64 INT32_MAX_VALUE = 2147483647;

// parse_* helpers return the advanced pointer, or p unchanged on failure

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
    else out = mag > max_positive ? (std::numeric_limits<pppp_int64>::max)() : static_cast<pppp_int64>(mag);
    return q;
}

// acceptance follows osu.Game Parsing, independent of gameplay clamping and
// the raw-field storage types
// std::clamp (C++17), low when v < low, high when high < v, otherwise v, NaN stays NaN
template <typename T>
inline T clamp_value(T v, T low, T high) {
    return v < low ? low : (high < v ? high : v);
}

inline const char* parse_short_decimal(const char* p, const char* end, double& out) {
    static const pppp_uint64 POW10_U64[10] = {
        static_cast<pppp_uint64>(1u),         static_cast<pppp_uint64>(10u),
        static_cast<pppp_uint64>(100u),       static_cast<pppp_uint64>(1000u),
        static_cast<pppp_uint64>(10000u),     static_cast<pppp_uint64>(100000u),
        static_cast<pppp_uint64>(1000000u),   static_cast<pppp_uint64>(10000000u),
        static_cast<pppp_uint64>(100000000u), static_cast<pppp_uint64>(1000000000u)};
    static const double POW10_D[18] = {1e0, 1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,
                                       1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17};
    const bool negative = p < end && *p == '-';
    if (negative) ++p;
    const unsigned integer_digits = digit_run8(p, end);
    if (!integer_digits || integer_digits > 8) return 0;
    pppp_uint64 mantissa = swar_parse_u64(p, integer_digits, end);
    p += integer_digits;
    unsigned fraction_digits = 0;
    if (p < end && *p == '.') {
        ++p;
        const unsigned first = digit_run8(p, end);
        const unsigned second = first == 8 ? digit_run8(p + 8, end) : 0;
        fraction_digits = first + second;
        if (!first || integer_digits + fraction_digits > 17) return 0;
        mantissa = mantissa * POW10_U64[first] + swar_parse_u64(p, first, end);
        if (second) mantissa = mantissa * POW10_U64[second] + swar_parse_u64(p + 8, second, end);
        p += fraction_digits;
    }
    if ((p < end && is_digit(*p)) || mantissa > (static_cast<pppp_uint64>(1) << 53)) return 0;
    const double magnitude = static_cast<double>(mantissa) / POW10_D[fraction_digits];
    out = negative ? -magnitude : magnitude;
    return p;
}

// a scanned decimal, [-]integer[.fraction][(e|E)[+|-]exponent]
struct DecimalNumber {
    const char* integer_begin;
    size_t integer_length;
    const char* fraction_begin;
    size_t fraction_length;
    pppp_int64 exponent; // explicit exponent, 0 when absent, capped by the scanner
    bool negative;
};

namespace {
    const int MAX_DECIMAL_DIGITS = 800;
    const unsigned MAX_SHIFT = 60; // 2^60 * 9 fits an unsigned 64-bit accumulator

    struct Decimal {
        unsigned char d[MAX_DECIMAL_DIGITS]; // digits '0'..'9'
        int nd; // digit count
        int dp; // decimal point: value = 0.d[0]d[1]... * 10^dp
        bool neg;
        bool trunc; // nonzero digits lost beyond kMaxDecimalDigits
    };

    struct FloatInfo {
        unsigned mantbits;
        unsigned expbits;
        int bias;
    };

    void trim_decimal(Decimal& a) {
        while (a.nd > 0 && a.d[a.nd - 1] == '0') a.nd--;
        if (a.nd == 0) a.dp = 0;
    }

    void decimal_set(Decimal& b, const DecimalNumber& number) {
        b.nd = 0;
        b.dp = 0;
        b.neg = number.negative;
        b.trunc = false;
        for (int part = 0; part < 2; part++) {
            const char* p = part == 0 ? number.integer_begin : number.fraction_begin;
            const size_t length = part == 0 ? number.integer_length : number.fraction_length;
            if (part == 1) b.dp = b.nd; // the decimal point sits after the integer digits
            for (size_t i = 0; i < length; i++) {
                const char c = p[i];
                if (c == '0' && b.nd == 0) { // ignore leading zeros
                    b.dp--;
                    continue;
                }
                if (b.nd < MAX_DECIMAL_DIGITS) {
                    b.d[b.nd] = static_cast<unsigned char>(c);
                    b.nd++;
                } else if (c != '0') {
                    b.trunc = true;
                }
            }
        }
        if (number.fraction_begin == 0) b.dp = b.nd;
        // the exponent shifts the decimal point, its magnitude is capped by the
        // scanner and the point cannot overflow an int
        b.dp += static_cast<int>(number.exponent);
        trim_decimal(b);
    }

    // left-shift cutoffs, multiplying by 2^k adds delta digits when the
    // leading digits are >= the decimal 5^k, else delta - 1, since
    // 2^k * 5^k = 10^k
    struct LeftCheat {
        int delta;
        char cutoff[64];
    };

    const LeftCheat& left_cheat(unsigned k) {
        static LeftCheat table[MAX_SHIFT + 1];
        static bool built = false;
        if (!built) {
            // 5^k as decimal digits, built by repeated multiplication of the digit string
            unsigned char digits[64];
            int count = 1;
            digits[0] = 1;
            table[0].delta = 0;
            table[0].cutoff[0] = 0;
            for (unsigned k2 = 1; k2 <= MAX_SHIFT; k2++) {
                int carry = 0;
                for (int i = 0; i < count; i++) {
                    const int value = digits[i] * 5 + carry;
                    digits[i] = static_cast<unsigned char>(value % 10);
                    carry = value / 10;
                }
                while (carry) {
                    digits[count++] = static_cast<unsigned char>(carry % 10);
                    carry /= 10;
                }
                table[k2].delta = static_cast<int>(k2) + 1 - count;
                for (int i = 0; i < count; i++)
                    table[k2].cutoff[i] = static_cast<char>('0' + digits[count - 1 - i]);
                table[k2].cutoff[count] = 0;
            }
            built = true;
        }
        return table[k];
    }

    bool prefix_is_less_than(const unsigned char* b, int nb, const char* s) {
        for (int i = 0; s[i]; i++) {
            if (i >= nb) return true;
            if (b[i] != static_cast<unsigned char>(s[i])) return b[i] < static_cast<unsigned char>(s[i]);
        }
        return false;
    }

    // multiply by 2^k, 0 < k <= kMaxShift
    void left_shift(Decimal& a, unsigned k) {
        const LeftCheat& cheat = left_cheat(k);
        int delta = cheat.delta;
        if (prefix_is_less_than(a.d, a.nd, cheat.cutoff)) delta--;

        int r = a.nd; // read index
        int w = a.nd + delta; // write index
        pppp_uint64 n = 0;
        for (r--; r >= 0; r--) {
            n += static_cast<pppp_uint64>(a.d[r] - '0') << k;
            const pppp_uint64 quo = n / 10;
            const pppp_uint64 rem = n - 10 * quo;
            w--;
            if (w < MAX_DECIMAL_DIGITS) a.d[w] = static_cast<unsigned char>(rem + '0');
            else if (rem != 0) a.trunc = true;
            n = quo;
        }
        while (n > 0) {
            const pppp_uint64 quo = n / 10;
            const pppp_uint64 rem = n - 10 * quo;
            w--;
            if (w < MAX_DECIMAL_DIGITS) a.d[w] = static_cast<unsigned char>(rem + '0');
            else if (rem != 0) a.trunc = true;
            n = quo;
        }
        a.nd += delta;
        if (a.nd >= MAX_DECIMAL_DIGITS) a.nd = MAX_DECIMAL_DIGITS;
        a.dp += delta;
        trim_decimal(a);
    }

    // divide by 2^k, 0 < k <= kMaxShift
    void right_shift(Decimal& a, unsigned k) {
        int r = 0; // read pointer
        int w = 0; // write pointer
        pppp_uint64 n = 0;
        for (; (n >> k) == 0; r++) {
            if (r >= a.nd) {
                if (n == 0) { // a == 0
                    a.nd = 0;
                    return;
                }
                while ((n >> k) == 0) {
                    n = n * 10;
                    r++;
                }
                break;
            }
            n = n * 10 + static_cast<pppp_uint64>(a.d[r] - '0');
        }
        a.dp -= r - 1;
        const pppp_uint64 mask = (static_cast<pppp_uint64>(1) << k) - 1;
        for (; r < a.nd; r++) {
            const pppp_uint64 c = static_cast<pppp_uint64>(a.d[r] - '0');
            const pppp_uint64 dig = n >> k;
            n &= mask;
            a.d[w] = static_cast<unsigned char>(dig + '0');
            w++;
            n = n * 10 + c;
        }
        while (n > 0) {
            const pppp_uint64 dig = n >> k;
            n &= mask;
            if (w < MAX_DECIMAL_DIGITS) {
                a.d[w] = static_cast<unsigned char>(dig + '0');
                w++;
            } else if (dig > 0) {
                a.trunc = true;
            }
            n = n * 10;
        }
        a.nd = w;
        trim_decimal(a);
    }

    void shift(Decimal& a, int k) {
        if (a.nd == 0) return;
        if (k > 0) {
            while (k > static_cast<int>(MAX_SHIFT)) {
                left_shift(a, MAX_SHIFT);
                k -= static_cast<int>(MAX_SHIFT);
            }
            left_shift(a, static_cast<unsigned>(k));
        } else if (k < 0) {
            while (k < -static_cast<int>(MAX_SHIFT)) {
                right_shift(a, MAX_SHIFT);
                k += static_cast<int>(MAX_SHIFT);
            }
            right_shift(a, static_cast<unsigned>(-k));
        }
    }

    // round to an integer at digit position nd
    bool should_round_up(const Decimal& a, int nd) {
        if (nd < 0 || nd >= a.nd) return false;
        if (a.d[nd] == '5' && nd + 1 == a.nd) { // exactly halfway, round to even
            // truncated values are higher than recorded, always round up
            if (a.trunc) return true;
            return nd > 0 && ((a.d[nd - 1] - '0') % 2 == 1);
        }
        return a.d[nd] >= '5'; // not halfway, the digit decides
    }

    // integer part rounded to nearest-even, the decimal is scaled to fit 64 bits
    pppp_uint64 rounded_integer(const Decimal& a) {
        if (a.dp > 20) return (std::numeric_limits<pppp_uint64>::max)();
        int i;
        pppp_uint64 n = 0;
        for (i = 0; i < a.dp && i < a.nd; i++) n = n * 10 + static_cast<pppp_uint64>(a.d[i] - '0');
        for (; i < a.dp; i++) n *= 10;
        if (should_round_up(a, a.dp)) n++;
        return n;
    }

    const int POW_TAB[] = {1, 3, 6, 9, 13, 16, 19, 23, 26};
    const int POW_TAB_SIZE = 9;

    // bits of the nearest floating-point value of d, false on overflow
    bool float_bits(Decimal& d, const FloatInfo& flt, pppp_uint64& bits) {
        int exp = 0;
        pppp_uint64 mant = 0;
        bool overflow = false;

        if (d.nd == 0) {
            mant = 0;
            exp = flt.bias;
        } else if (d.dp > 310) {
            overflow = true;
        } else if (d.dp < -330) {
            mant = 0;
            exp = flt.bias;
        } else {
            // scale by powers of two until in range [0.5, 1.0)
            while (d.dp > 0) {
                const int n = d.dp >= POW_TAB_SIZE ? 27 : POW_TAB[d.dp];
                shift(d, -n);
                exp += n;
            }
            while (d.dp < 0 || (d.dp == 0 && d.d[0] < '5')) {
                const int n = -d.dp >= POW_TAB_SIZE ? 27 : POW_TAB[-d.dp];
                shift(d, n);
                exp -= n;
            }
            // the decimal range is [0.5,1), the float range is [1,2)
            exp--;
            // the minimum exponent is flt.bias+1, a smaller exponent is raised
            // and d adjusted
            if (exp < flt.bias + 1) {
                const int n = flt.bias + 1 - exp;
                shift(d, -n);
                exp += n;
            }
            if (exp - flt.bias >= (1 << flt.expbits) - 1) {
                overflow = true;
            } else {
                // extract 1+mantbits bits
                shift(d, static_cast<int>(1 + flt.mantbits));
                mant = rounded_integer(d);
                // rounding may add a bit, shift down
                if (mant == (static_cast<pppp_uint64>(2) << flt.mantbits)) {
                    mant >>= 1;
                    exp++;
                    if (exp - flt.bias >= (1 << flt.expbits) - 1) overflow = true;
                }
                // denormalized
                if ((mant & (static_cast<pppp_uint64>(1) << flt.mantbits)) == 0) exp = flt.bias;
            }
        }
        if (overflow) return false;

        bits = mant & ((static_cast<pppp_uint64>(1) << flt.mantbits) - 1);
        bits |= static_cast<pppp_uint64>((exp - flt.bias) & ((1 << flt.expbits) - 1)) << flt.mantbits;
        if (d.neg) bits |= static_cast<pppp_uint64>(1) << flt.mantbits << flt.expbits;
        return true;
    }

    // Clinger's fast path, an integer mantissa that fits the significand exactly,
    // times or divided by an exactly representable power of ten, is one correctly
    // rounded operation
    const double POW10_DOUBLE[23] = {1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
                                     1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
    const float POW10_FLOAT[11] = {1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f, 1e8f, 1e9f, 1e10f};

    // significant digits as an integer, at most 19, with the exponent for
    // mantissa * 10^exponent, false with more than 19 digits
    bool significand(const DecimalNumber& number, pppp_uint64& mantissa, pppp_int64& exponent) {
        mantissa = 0;
        int digits = 0;
        int fraction_digits = 0;
        for (int part = 0; part < 2; part++) {
            const char* p = part == 0 ? number.integer_begin : number.fraction_begin;
            const size_t length = part == 0 ? number.integer_length : number.fraction_length;
            for (size_t i = 0; i < length; i++) {
                const char c = p[i];
                if (part == 1) fraction_digits++;
                if (c == '0' && digits == 0) continue; // leading zeros
                if (digits == 19) return false;
                mantissa = mantissa * 10 + static_cast<pppp_uint64>(c - '0');
                digits++;
            }
        }
        exponent = number.exponent - fraction_digits;
        return true;
    }

} // namespace

// scans fast_float syntax, an optional leading '-', a trailing 'e' without
// digits is not consumed, returns the end or p with no digit, no inf/nan
inline const char* scan_decimal(const char* p, const char* end, DecimalNumber& out) {
    const char* start = p;
    out.negative = false;
    out.exponent = 0;
    out.fraction_begin = 0;
    out.fraction_length = 0;
    if (p < end && *p == '-') {
        out.negative = true;
        ++p;
    }
    out.integer_begin = p;
    while (p < end && is_digit(*p)) ++p;
    out.integer_length = static_cast<size_t>(p - out.integer_begin);
    size_t digit_count = out.integer_length;
    if (p < end && *p == '.') {
        ++p;
        out.fraction_begin = p;
        while (p < end && is_digit(*p)) ++p;
        out.fraction_length = static_cast<size_t>(p - out.fraction_begin);
        digit_count += out.fraction_length;
    }
    if (digit_count == 0) return start;
    if (p < end && (*p == 'e' || *p == 'E')) {
        const char* location_of_e = p;
        ++p;
        bool negative_exponent = false;
        if (p < end && *p == '-') {
            negative_exponent = true;
            ++p;
        } else if (p < end && *p == '+') {
            ++p;
        }
        if (p >= end || !is_digit(*p)) {
            p = location_of_e; // not an exponent
        } else {
            pppp_int64 exp_number = 0;
            while (p < end && is_digit(*p)) {
                if (exp_number < 0x10000) exp_number = 10 * exp_number + (*p - '0');
                ++p;
            }
            out.exponent = negative_exponent ? -exp_number : exp_number;
        }
    }
    return p;
}

// correctly rounded conversions, false on overflow, a value that rounds to
// zero is accepted as ±0
inline bool decimal_to_double(const DecimalNumber& number, double& out) {
    pppp_uint64 mantissa;
    pppp_int64 exponent;
    if (significand(number, mantissa, exponent)) {
        if (mantissa == 0) {
            out = number.negative ? -0.0 : 0.0;
            return true;
        }
        if (mantissa <= (static_cast<pppp_uint64>(1) << 53) && exponent >= -22 && exponent <= 22) {
            double value = static_cast<double>(mantissa);
            if (exponent < 0) value /= POW10_DOUBLE[-exponent];
            else value *= POW10_DOUBLE[exponent];
            out = number.negative ? -value : value;
            return true;
        }
    }
    Decimal d;
    decimal_set(d, number);
    FloatInfo info;
    info.mantbits = 52;
    info.expbits = 11;
    info.bias = -1023;
    pppp_uint64 bits;
    if (!float_bits(d, info, bits)) return false;
    std::memcpy(&out, &bits, sizeof(out));
    return true;
}

inline bool decimal_to_float(const DecimalNumber& number, float& out) {
    pppp_uint64 mantissa;
    pppp_int64 exponent;
    if (significand(number, mantissa, exponent)) {
        if (mantissa == 0) {
            out = number.negative ? -0.0f : 0.0f;
            return true;
        }
        if (mantissa <= (static_cast<pppp_uint64>(1) << 24) && exponent >= -10 && exponent <= 10) {
            float value = static_cast<float>(mantissa);
            if (exponent < 0) value /= POW10_FLOAT[-exponent];
            else value *= POW10_FLOAT[exponent];
            out = number.negative ? -value : value;
            return true;
        }
    }
    Decimal d;
    decimal_set(d, number);
    FloatInfo info;
    info.mantbits = 23;
    info.expbits = 8;
    info.bias = -127;
    pppp_uint64 bits;
    if (!float_bits(d, info, bits)) return false;
    const unsigned bits32 = static_cast<unsigned>(bits);
    std::memcpy(&out, &bits32, sizeof(out));
    return true;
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

inline const char* parse_osu_int(const char* p, const char* end, pppp_int64& out) {
    const char* first = skip_numeric_space(p, end);
    const char* q = parse_i64(first, end, out);
    if (q == first || out < -static_cast<pppp_int64>(INT32_MAX_VALUE) || out > INT32_MAX_VALUE) return p;
    return skip_numeric_space(q, end);
}

// decimal with at most 8 integer and 17 total digits, below 2^53, the digits
// form an exact integer and 10^fraction is exact so one division rounds
inline const char* parse_osu_double(const char* p, const char* end, double& out,
                                    double limit = INT32_MAX_VALUE) {
    const char* first = skip_numeric_space(p, end);
    const char* q = bounded_double(first, end, out);
    // one absolute-value bound rejects infinities and NaN
    if (q == first || !(std::fabs(out) <= limit)) return p;
    return skip_numeric_space(q, end);
}

inline const char* parse_osu_float(const char* p, const char* end, float& out,
                                   float limit = static_cast<float>(INT32_MAX_VALUE)) {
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

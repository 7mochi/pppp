inline unsigned load_u32_le(const char* p) {
    unsigned value;
    std::memcpy(&value, p, 4);
    return value;
}

inline pppp_uint64 load_u64_le(const char* p) {
    pppp_uint64 value;
    std::memcpy(&value, p, 8);
    return value;
}

// nonzero bytes mark the non-digits among the next 8 bytes, exactly up to
// and including the first one
inline pppp_uint64 nondigit_bytes8(const char* p) {
    const pppp_uint64 chunk = load_u64_le(p);
    const pppp_uint64 high = (static_cast<pppp_uint64>(0xF0F0F0F0u) << 32) | 0xF0F0F0F0u;
    const pppp_uint64 threes = (static_cast<pppp_uint64>(0x30303030u) << 32) | 0x30303030u;
    return ((chunk & high) ^ threes) |
           (((chunk + ((static_cast<pppp_uint64>(0x06060606u) << 32) | 0x06060606u)) & high) ^ threes);
}

// number of leading ASCII digits in the next 8 bytes, bounded by end
inline unsigned digit_run8(const char* p, const char* end) {
    if (end - p >= 8) {
        const pppp_uint64 nondigit = nondigit_bytes8(p);
        if (nondigit == 0) return 8;
        return trailing_zeros(nondigit) >> 3;
    }

    unsigned run = 0;
    while (run < 8 && p + run < end && static_cast<unsigned char>(p[run] - '0') <= 9) run++;
    return run;
}

// convert len (1..4) leading digits at p
inline unsigned swar_parse_u32(const char* p, unsigned len, const char* end) {
    if (p + 4 <= end) {
        unsigned c = load_u32_le(p) & 0x0F0F0F0F;
        c <<= 8 * (4 - len);
        c = (c * 2561u) >> 8;
        return ((c & 0x00FF00FF) * 6553601u) >> 16;
    }

    unsigned value = 0;
    for (unsigned i = 0; i < len; i++) value = value * 10 + static_cast<unsigned>(p[i] - '0');
    return value;
}

// convert len (1..8) leading digits at p
inline pppp_uint64 swar_parse_u64(const char* p, unsigned len, const char* end) {
    if (p + 8 <= end) {
        pppp_uint64 c = load_u64_le(p) & ((static_cast<pppp_uint64>(0x0F0F0F0Fu) << 32) | 0x0F0F0F0Fu);
        c <<= 8 * (8 - len);
        c = (c * static_cast<pppp_uint64>(2561u)) >> 8;
        c = ((c & ((static_cast<pppp_uint64>(0x00FF00FFu) << 32) | 0x00FF00FFu)) *
             static_cast<pppp_uint64>(6553601u)) >>
            16;
        return ((c & ((static_cast<pppp_uint64>(0x0000FFFFu) << 32) | 0x0000FFFFu)) *
                ((static_cast<pppp_uint64>(10000u) << 32) | 1u)) >>
               32;
    }
    pppp_uint64 value = 0;
    for (unsigned i = 0; i < len; i++) value = value * 10 + static_cast<unsigned>(p[i] - '0');
    return value;
}

// fast path for slider lengths. at most 8 integer and 17 total digits, below
// 2^53, the digits form an exact integer and 10^fraction is exact so one
// division rounds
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
    unsigned fraction_digits = 0;
    p += integer_digits;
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

    if ((p < end && utils::is_digit(*p)) || mantissa > (static_cast<pppp_uint64>(1) << 53)) return 0;
    const double magnitude = static_cast<double>(mantissa) / POW10_D[fraction_digits];
    out = negative ? -magnitude : magnitude;

    return p;
}

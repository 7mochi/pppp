// checks four ascii digits in the low bytes of four 16-bit lanes
inline bool four_sample_digits(pppp_uint64 text) {
    const pppp_uint64 lanes = (static_cast<pppp_uint64>(0x01000100u) << 32) | 0x01000100u;
    const pppp_uint64 low = text & ((static_cast<pppp_uint64>(0x00ff00ffu) << 32) | 0x00ff00ffu);
    const pppp_uint64 add_d = (static_cast<pppp_uint64>(0x00d000d0u) << 32) | 0x00d000d0u;
    const pppp_uint64 add_c = (static_cast<pppp_uint64>(0x00c600c6u) << 32) | 0x00c600c6u;
    return ((low + add_d) & ~(low + add_c) & lanes) == lanes;
}

inline bool short_sample(const char* p) {
#if defined(PPPP_ENGINE_SSE2)
    const __m128i text = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(p));
    // digit slots bias to [-128,-119] and separator slots to -128
    // cmpgt checks those ranges
    const __m128i biased = _mm_add_epi8(text, _mm_set1_epi16(0x4650));
    const __m128i invalid = _mm_cmpgt_epi8(biased, _mm_set1_epi16(-32631));
    return (_mm_movemask_epi8(invalid) & 0xff) == 0;
#else
    const pppp_uint64 text = load_u64_le(p);
    const pppp_uint64 separators = (static_cast<pppp_uint64>(0xff00ff00u) << 32) | 0xff00ff00u;
    const pppp_uint64 colons = (static_cast<pppp_uint64>(0x3a003a00u) << 32) | 0x3a003a00u;
    return (text & separators) == colons && four_sample_digits(text);
#endif
}

// validates the sample's numeric fields, ignores trailing fields
inline bool valid_sample(nonstd::string_view sample, bool banks_only = false) {
    if (sample.empty()) return true;
    if (sample.size() == 3 && sample[1] == ':' && utils::is_digit(sample[0]) && utils::is_digit(sample[2]))
        return true;
    // handles the editor's d:d form without four integer conversions
    if (sample.size() >= 8 && short_sample(sample.data())) return true;

    const char* p = sample.data();
    const char* end = p + sample.size();
    for (int i = 0; i < (banks_only ? 2 : 4); ++i) {
        pppp_int64 value;
        const char* q = utils::parse_osu_int(p, end, value);
        if (q == p || (q < end && *q != ':')) return false;
        if (q == end) return i >= 1;
        p = q + 1;
    }

    return true; // a fifth field is an arbitrary filename
}

// editor edge sets for an unrepeated slider look like "d:d|d:d", the 8-byte
// fast path needs the byte after the 7th
inline bool short_edge_sets(const char* p, const char* end) {
    if (p + 7 < end) {
#if defined(PPPP_ENGINE_SSE2)
        const __m128i text = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(p));
        const __m128i biased = _mm_add_epi8(text, _mm_set_epi32(0, 0, 0x00504650, 0x04504650));
        const __m128i invalid = _mm_cmpgt_epi8(biased, _mm_set1_epi16(-32631));
        return (_mm_movemask_epi8(invalid) & 0x7f) == 0;
#else
        const pppp_uint64 text = load_u64_le(p);
        const pppp_uint64 separators = (static_cast<pppp_uint64>(0x0000ff00u) << 32) | 0xff00ff00u;
        const pppp_uint64 pipes = (static_cast<pppp_uint64>(0x00003a00u) << 32) | 0x7c003a00u;
        return (text & separators) == pipes && four_sample_digits(text);
#endif
    }
    return p[1] == ':' && p[3] == '|' && p[5] == ':' && utils::is_digit(p[0]) && utils::is_digit(p[2]) &&
           utils::is_digit(p[4]) && utils::is_digit(p[6]);
}

// validates the edge sets, valid lists are dropped because the model has no
// sample-bank field
inline bool valid_edge_sets(nonstd::string_view sets, int slides, const char* end) {
    if (sets.empty()) return true;
    if (sets.size() == 7 && short_edge_sets(sets.data(), end)) return true;

    const char* p = sets.data();
    const char* sets_end = p + sets.size();
    const int nodes = (slides > 0 ? slides : 1) + 1;
    for (int i = 0; i < nodes; ++i) {
        // fast path for single-digit bank pairs, other values go through valid_sample
        if (sets_end - p >= 3 && p[1] == ':' && utils::is_digit(p[0]) && utils::is_digit(p[2])) {
            if (sets_end - p == 3) return true;
            if (p[3] == '|') {
                p += 4;
                continue;
            }
        }

        const char* next = find_byte('|', p, sets_end);
        if (!valid_sample(nonstd::string_view(p, static_cast<size_t>(next - p)))) return false;
        if (next == sets_end) break;
        p = next + 1;
    }

    return true;
}

inline nonstd::optional<nonstd::string_view> parse_hit_sample(const char* p, const char* end,
                                                              bool banks_only = false) {
    if (end - p == 8 && short_sample(p)) return nonstd::string_view(p, 8);

    const char* sample_end = find_byte(',', p, end);
    const nonstd::string_view sample(p, static_cast<size_t>(sample_end - p));
    if (!valid_sample(sample, banks_only)) return nonstd::optional<nonstd::string_view>();

    return sample;
}

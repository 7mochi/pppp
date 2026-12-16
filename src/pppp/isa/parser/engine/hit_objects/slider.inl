struct ParsedSliderPoint {
    utils::Vector2 point;
    const char* end;
};

// lazer bounds x/y by +-131072, stable has no bound
inline float coordinate_limit(pppp::Client::Value client) {
    return client == pppp::Client::LAZER ? 131072.0f : 2147483520.0f;
}

// lazer bounds the slider length by +-131072, stable has no bound
inline double slider_length_limit(pppp::Client::Value client) {
    return client == pppp::Client::LAZER ? 131072.0 : std::numeric_limits<double>::max();
}

// true for a "|x" token that ends at '|', ',' or the line end, not a point
inline bool one_character_token(const char* p, const char* end) {
    if (p + 1 >= end || p[1] == '|' || p[1] == ',') return false;
    return p + 2 == end || p[2] == '|' || p[2] == ',';
}

inline bool is_ascii_letter(char value) { return static_cast<unsigned char>((value | 0x20) - 'a') < 26; }

inline bool parse_curve_type(char value, pppp::SliderPathType& out) {
    switch (value) {
        case 'B': out = pppp::SLIDER_PATH_BEZIER; return true;
        case 'C': out = pppp::SLIDER_PATH_CATMULL; return true;
        case 'L': out = pppp::SLIDER_PATH_LINEAR; return true;
        case 'P': out = pppp::SLIDER_PATH_PERFECT_CURVE; return true;
        default: return false;
    }
}

#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
// one 16-byte entry per (x_digits, y_digits) pair, 0x80 lanes decode to zero
struct PPPP_ALIGNED(16) SliderPointShuffle {
    signed char bytes[16];
};

inline void make_slider_point_shuffles(SliderPointShuffle* out) {
    for (int x = 1; x <= 4; ++x) {
        for (int y = 1; y <= 4; ++y) {
            SliderPointShuffle& s = out[(x - 1) * 4 + y - 1];
            for (int i = 0; i < 16; ++i) s.bytes[i] = static_cast<signed char>(0x80);
            for (int i = 0; i < x; ++i) s.bytes[4 - x + i] = static_cast<signed char>(1 + i);
            for (int i = 0; i < y; ++i) s.bytes[8 - y + i] = static_cast<signed char>(x + 2 + i);
        }
    }
}

struct SliderPointShuffleTable {
    SliderPointShuffle entries[16];
    SliderPointShuffleTable() { make_slider_point_shuffles(entries); }
};
static const SliderPointShuffleTable SLIDER_POINT_SHUFFLE_TABLE;
static const SliderPointShuffle (&SLIDER_POINT_SHUFFLES)[16] = SLIDER_POINT_SHUFFLE_TABLE.entries;

// one entry per (x0, y0, x1, y1) digit counts of two adjacent points, 1..3 each
struct PPPP_ALIGNED(16) SliderPairShuffle {
    signed char bytes[16];
};

inline void make_slider_pair_shuffles(SliderPairShuffle* out) {
    for (int x0 = 1; x0 <= 3; ++x0) {
        for (int y0 = 1; y0 <= 3; ++y0) {
            for (int x1 = 1; x1 <= 3; ++x1) {
                for (int y1 = 1; y1 <= 3; ++y1) {
                    SliderPairShuffle& s = out[(((x0 - 1) * 3 + (y0 - 1)) * 3 + (x1 - 1)) * 3 + (y1 - 1)];
                    for (int i = 0; i < 16; ++i) s.bytes[i] = static_cast<signed char>(0x80);
                    for (int i = 0; i < x0; ++i) s.bytes[4 - x0 + i] = static_cast<signed char>(1 + i);
                    for (int i = 0; i < y0; ++i) s.bytes[8 - y0 + i] = static_cast<signed char>(x0 + 2 + i);
                    const int first_end = x0 + y0 + 2;
                    for (int i = 0; i < x1; ++i)
                        s.bytes[12 - x1 + i] = static_cast<signed char>(first_end + 1 + i);
                    const int second_colon = first_end + 1 + x1;
                    for (int i = 0; i < y1; ++i)
                        s.bytes[16 - y1 + i] = static_cast<signed char>(second_colon + 1 + i);
                }
            }
        }
    }
}

struct SliderPairShuffleTable {
    SliderPairShuffle entries[81];
    SliderPairShuffleTable() { make_slider_pair_shuffles(entries); }
};
static const SliderPairShuffleTable SLIDER_PAIR_SHUFFLE_TABLE;
static const SliderPairShuffle (&SLIDER_PAIR_SHUFFLES)[81] = SLIDER_PAIR_SHUFFLE_TABLE.entries;

#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_SSSE3)
inline __m128i load16(const char* p) { return _mm_loadu_si128(reinterpret_cast<const __m128i*>(p)); }

inline utils::Vector2 decode_slider_point(__m128i input, unsigned x_digits, unsigned y_digits,
                                          const HitObjectParseConstants& constants) {
    const SliderPointShuffle& shuffle = SLIDER_POINT_SHUFFLES[(x_digits - 1) * 4 + y_digits - 1];
#if defined(PPPP_ENGINE_AVX2)
    const __m128i zero = _mm256_castsi256_si128(constants.zero);
#else
    const __m128i zero = constants.zero;
#endif
    const __m128i placed = _mm_shuffle_epi8(_mm_sub_epi8(input, zero),
                                            _mm_load_si128(reinterpret_cast<const __m128i*>(shuffle.bytes)));
    const __m128i coordinates =
        _mm_madd_epi16(_mm_maddubs_epi16(placed, constants.pair_weights), constants.word_weights);
    const __m128 positions = _mm_cvtepi32_ps(coordinates);
    utils::Vector2 point;
#if defined(_M_X64) || defined(__x86_64__)
    const pppp_uint64 bits = static_cast<pppp_uint64>(_mm_cvtsi128_si64(_mm_castps_si128(positions)));
    std::memcpy(&point, &bits, sizeof(point));
#else
    _mm_storel_epi64(reinterpret_cast<__m128i*>(&point), _mm_castps_si128(positions));
#endif
    return point;
}
#else
inline uint8x16_t load16(const char* p) { return vld1q_u8(reinterpret_cast<const unsigned char*>(p)); }

inline utils::Vector2 decode_slider_point(uint8x16_t input, unsigned x_digits, unsigned y_digits,
                                          const HitObjectParseConstants& constants) {
    const SliderPointShuffle& shuffle = SLIDER_POINT_SHUFFLES[(x_digits - 1) * 4 + y_digits - 1];
    const uint8x16_t placed = vqtbl1q_u8(vsubq_u8(input, constants.zero),
                                         vld1q_u8(reinterpret_cast<const unsigned char*>(shuffle.bytes)));
    const uint32x4_t coordinates = decimal_groups(placed);
    const float32x4_t positions = vcvtq_f32_u32(coordinates);
    const pppp_uint64 bits = vgetq_lane_u64(vreinterpretq_u64_f32(positions), 0);

    utils::Vector2 point;
    std::memcpy(&point, &bits, sizeof(point));
    return point;
}
#endif
#endif

inline bool parse_slider_point(const char* p, const char* end, bool lazer_format, float limit,
                               ParsedSliderPoint& out) {
    const char* coordinate = p + 1;

    float x;
    unsigned digits = digit_run8(coordinate, end);
    if (digits >= 1 && digits <= 4 && digits < static_cast<size_t>(end - coordinate) &&
        coordinate[digits] == ':') {
        x = static_cast<float>(swar_parse_u32(coordinate, digits, end));
        coordinate += digits;
    } else {
        const char* next = utils::parse_osu_float(coordinate, end, x, limit);
        if (next == coordinate || next >= end || *next != ':') return false;
        if (!lazer_format) x = static_cast<float>(static_cast<int>(x));
        coordinate = next;
    }
    ++coordinate;

    float y;
    digits = digit_run8(coordinate, end);
    if (digits >= 1 && digits <= 4 && digits < static_cast<size_t>(end - coordinate) &&
        (coordinate[digits] == ':' || coordinate[digits] == '|' || coordinate[digits] == ',')) {
        y = static_cast<float>(swar_parse_u32(coordinate, digits, end));
        coordinate += digits;
    } else {
        const char* next = utils::parse_osu_float(coordinate, end, y, limit);
        if (next == coordinate) return false;
        if (!lazer_format) y = static_cast<float>(static_cast<int>(y));
        coordinate = next;
    }

    // osu! uses only the first two ':'-separated values
    if (coordinate < end && *coordinate == ':')
        while (coordinate < end && *coordinate != '|' && *coordinate != ',') ++coordinate;
    out.point.x = x;
    out.point.y = y;
    out.end = coordinate;

    return true;
}

#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
#if defined(PPPP_ENGINE_NEON)
inline unsigned marks(pppp_uint64 mask, unsigned offset) {
    return static_cast<unsigned>((mask >> ((4 * offset) & 63)) & 1);
}

inline const char* parse_short_slider_points(utils::Vector2* points, size_t& count, const char* p,
                                             const HitObjectParseConstants& constants) {
    const uint8x16_t text = vld1q_u8(reinterpret_cast<const unsigned char*>(p + 1));
    const pppp_uint64 colons = nibble_mask16(vceqq_u8(text, broadcast_byte<':'>()));
    const pppp_uint64 pipes = nibble_mask16(vceqq_u8(text, broadcast_byte<'|'>()));
    const pppp_uint64 commas = nibble_mask16(vceqq_u8(text, constants.comma));
    const pppp_uint64 ends = pipes | commas;
    pppp_uint64 boundaries =
        nibble_mask16(nondigit_bytes16(text)) & ((static_cast<pppp_uint64>(0x11111111u) << 32) | 0x11111111u);
    const unsigned first_colon = trailing_zeros(boundaries) >> 2;
    boundaries &= boundaries - 1;
    const unsigned first_end = trailing_zeros(boundaries) >> 2;
    boundaries &= boundaries - 1;
    const unsigned second_colon = trailing_zeros(boundaries) >> 2;
    boundaries &= boundaries - 1;
    const unsigned second_end = trailing_zeros(boundaries) >> 2;

    const unsigned first_y_digits = first_end - first_colon - 1;
    if (((first_colon - 1) | (first_y_digits - 1)) > 3 || first_end > 15 ||
        !(marks(colons, first_colon) & marks(ends, first_end)))
        return p;

    const unsigned second_x_digits = second_colon - first_end - 1;
    const unsigned second_y_digits = second_end - second_colon - 1;
    const bool second = (((second_x_digits - 1) | (second_y_digits - 1)) <= 3) & (second_end <= 15) &
                        marks(pipes, first_end) & marks(colons, second_colon) & marks(ends, second_end);
    points[0] = decode_slider_point(load16(p), first_colon, first_y_digits, constants);
    if (second)
        points[1] = decode_slider_point(load16(p + 1 + first_end), ((second_x_digits - 1) & 3) + 1,
                                        ((second_y_digits - 1) & 3) + 1, constants);
    count = 1 + (second ? 1 : 0);
    const unsigned points_end = second ? second_end : first_end;
    const unsigned list_end = trailing_zeros(commas) >> 2;
    if (points_end == list_end) return p + 1 + list_end;
    return p + 1 + points_end;
}
#endif

// up to two ordinary "|x:y" points, returns p when the first is not that shape
inline const char* parse_ordinary_slider_points(utils::Vector2* points, size_t& count, const char* p,
                                                const HitObjectParseConstants& constants) {
#if defined(PPPP_ENGINE_NEON)
    {
        const char* short_end = parse_short_slider_points(points, count, p, constants);
        if (short_end != p) return short_end;
    }
#endif
    const Bytes32 bytes = load32(p);
    const unsigned non_digits = nondigit_mask32(bytes);
#if defined(PPPP_ENGINE_AVX2)
    // Common fixed-width points need no delimiter scan or shuffle-table index.
    if ((non_digits & 0xffu) == 0x11u && p[0] == '|' && p[4] == ':' && (p[8] == '|' || p[8] == ',')) {
        const __m128i digits =
            _mm_sub_epi8(_mm256_castsi256_si128(bytes), _mm256_castsi256_si128(constants.zero));
        // Right-align four three-digit coordinates in separate 32-bit lanes.
        const __m128i placed = _mm_shuffle_epi8(
            digits, _mm_setr_epi8(-128, 1, 2, 3, -128, 5, 6, 7, -128, 9, 10, 11, -128, 13, 14, 15));
        const __m128i coordinates =
            _mm_madd_epi16(_mm_maddubs_epi16(placed, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
        const __m128 positions = _mm_cvtepi32_ps(coordinates);

        __m128i* destination = reinterpret_cast<__m128i*>(points + count);
        if (p[8] == '|' && ((non_digits >> 8) & 0xffu) == 0x11u && p[12] == ':' &&
            (p[16] == '|' || p[16] == ',')) {
            _mm_storeu_si128(destination, _mm_castps_si128(positions));
            count += 2;
            return p + 16;
        }

        _mm_storel_epi64(destination, _mm_castps_si128(positions));
        ++count;
        return p + 8;
    }
#endif
    const pppp_uint64 colons = equal_mask32(bytes, broadcast_byte<':'>());
    const pppp_uint64 pipes = equal_mask32(bytes, broadcast_byte<'|'>());
    const pppp_uint64 commas = equal_mask32(bytes, constants.comma);
    const pppp_uint64 ends = pipes | commas;
    unsigned boundaries = non_digits & ~1u;
    const unsigned first_colon = trailing_zeros(boundaries);
    boundaries &= boundaries - 1;
    const unsigned first_end = trailing_zeros(boundaries);
    boundaries &= boundaries - 1;
    const unsigned second_colon = trailing_zeros(boundaries);
    boundaries &= boundaries - 1;
    const unsigned second_end = trailing_zeros(boundaries);

    const unsigned first_x_digits = first_colon - 1;
    const unsigned first_y_digits = first_end - first_colon - 1;
    if (((first_x_digits - 1) | (first_y_digits - 1)) > 3 ||
        !((colons >> first_colon) & (ends >> first_end) & 1))
        return p;

    const unsigned second_x_digits = second_colon - first_end - 1;
    const unsigned second_y_digits = second_end - second_colon - 1;
    const bool second =
        (((second_x_digits - 1) | (second_y_digits - 1)) <= 3) &
        static_cast<bool>((pipes >> first_end) & (colons >> second_colon) & (ends >> second_end) & 1);
    if (second && first_x_digits <= 3 && first_y_digits <= 3 && second_x_digits <= 3 &&
        second_y_digits <= 3 && second_end <= 16) {
        const SliderPairShuffle& shuffle = SLIDER_PAIR_SHUFFLES
            [(((first_x_digits - 1) * 3 + (first_y_digits - 1)) * 3 + (second_x_digits - 1)) * 3 +
             (second_y_digits - 1)];
#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_SSSE3)
#if defined(PPPP_ENGINE_AVX2)
        const __m128i zero = _mm256_castsi256_si128(constants.zero);
#else
        const __m128i zero = constants.zero;
#endif
        const __m128i placed = _mm_shuffle_epi8(
            _mm_sub_epi8(load16(p), zero), _mm_load_si128(reinterpret_cast<const __m128i*>(shuffle.bytes)));
        const __m128i coordinates = _mm_madd_epi16(
            _mm_maddubs_epi16(placed, _mm_setr_epi8(10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1)),
            _mm_setr_epi16(100, 1, 100, 1, 100, 1, 100, 1));
        const __m128 positions = _mm_cvtepi32_ps(coordinates);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(points + count), _mm_castps_si128(positions));
#else
        const uint8x16_t placed = vqtbl1q_u8(vsubq_u8(load16(p), constants.zero),
                                             vld1q_u8(reinterpret_cast<const unsigned char*>(shuffle.bytes)));
        const uint32x4_t coordinates = decimal_groups(placed);
        const float32x4_t positions = vcvtq_f32_u32(coordinates);
        vst1q_f32(reinterpret_cast<float*>(points + count), positions);
#endif
        count += 2;
        const unsigned list_end = trailing_zeros(commas);

        return second_end == list_end ? p + list_end : p + second_end;
    }
#if defined(PPPP_ENGINE_SSSE3)
    const SliderPointShuffle& first_shuffle =
        SLIDER_POINT_SHUFFLES[(first_x_digits - 1) * 4 + first_y_digits - 1];
    const SliderPointShuffle& second_shuffle =
        SLIDER_POINT_SHUFFLES[((second_x_digits - 1) & 3) * 4 + ((second_y_digits - 1) & 3)];
    const __m128i first_digits =
        _mm_shuffle_epi8(_mm_sub_epi8(load16(p), constants.zero),
                         _mm_load_si128(reinterpret_cast<const __m128i*>(first_shuffle.bytes)));
    const __m128i second_digits =
        _mm_shuffle_epi8(_mm_sub_epi8(load16(p + first_end), constants.zero),
                         _mm_load_si128(reinterpret_cast<const __m128i*>(second_shuffle.bytes)));
    const __m128 positions = _mm_cvtepi32_ps(decimal_groups(_mm_unpacklo_epi64(first_digits, second_digits)));
    std::memcpy(points, &positions, sizeof(positions));
#else
    points[0] = decode_slider_point(load16(p), first_x_digits, first_y_digits, constants);
    points[1] = decode_slider_point(load16(p + first_end), ((second_x_digits - 1) & 3) + 1,
                                    ((second_y_digits - 1) & 3) + 1, constants);
#endif
    count = 1 + (second ? 1 : 0);
    const unsigned points_end = second ? second_end : first_end;
    const unsigned list_end = trailing_zeros(commas);
    if (points_end == list_end) return p + list_end;
    return p + points_end;
}
#endif

// slider params after "type,hitSound,"
// curveType|x:y|...,slides,length[,edgeSounds,edgeSets][,hitSample]
// lazer starts a segment at each curve type, stable uses the last
// one-character token for the whole slider, b-spline degrees need v128,
// a letter other than B, C, L or P is Catmull
inline bool parse_slider_as(pppp::Beatmap& beatmap, pppp::HitObject& object, const char* p, const char* end,
                            bool lazer_format, pppp::Client::Value client) {
    if (p >= end) return false;

    std::vector<utils::Vector2> control_points;
    control_points.reserve(4);
    control_points.push_back(object.position); // the head is point 0
    std::vector<pppp::SliderSegment> segments;
    segments.reserve(1);

    const bool multi_segment = client == pppp::Client::LAZER;
    const float limit = coordinate_limit(client);

    const char first_token = *p++;
    pppp::SliderPathType known_curve_type;
    const bool known = parse_curve_type(first_token, known_curve_type);
    if (!known && !is_ascii_letter(first_token)) {
        // lazer rejects it, stable treats it as a marker unless it is '|' or ','
        if (client == pppp::Client::LAZER) return false;
        if (first_token == '|' || first_token == ',') return false;
    }
    // a letter other than B, C, L or P is Catmull
    const pppp::SliderPathType first_curve_type = known ? known_curve_type : pppp::SLIDER_PATH_CATMULL;

    int first_curve_degree = 0;
    if (first_curve_type == pppp::SLIDER_PATH_BEZIER && p < end && utils::is_digit(*p)) {
        // b-spline degrees need the v128 format
        if (!lazer_format) return false;

        pppp_int64 degree;
        const char* next = utils::parse_osu_int(p, end, degree);
        if (next == p || degree <= 0) return false; // parse_osu_int already bounds it

        first_curve_degree = static_cast<int>(degree);
        p = next;
    }

    pppp::SliderPathType current_curve_type = first_curve_type;
    int current_curve_degree = first_curve_degree;
    size_t segment_point_begin = 0;
    bool has_explicit_segments = false;

    while (p < end && *p == '|') {
#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
        utils::Vector2 ordinary[2];
        size_t ordinary_count = 0;
        const char* ordinary_end =
            parse_ordinary_slider_points(ordinary, ordinary_count, p, HIT_OBJECT_CONSTANTS);
        if (ordinary_end != p) {
            for (size_t i = 0; i < ordinary_count; ++i) control_points.push_back(ordinary[i]);
            p = ordinary_end;
            continue;
        }
#endif
        if (!multi_segment && one_character_token(p, end)) {
            // stable's rule, a one-character token is the whole slider's type,
            // the last one sets it, and one naming no type is ignored
            pppp::SliderPathType type;
            if (parse_curve_type(p[1], type)) current_curve_type = type;
            p += 2;
            continue;
        }

        const bool starts_segment = multi_segment && p + 1 < end && is_ascii_letter(p[1]);

        pppp::SliderPathType next_curve_type = current_curve_type;
        int next_curve_degree = current_curve_degree;
        if (starts_segment) {
            ++p;
            pppp::SliderPathType parsed;
            next_curve_type = parse_curve_type(*p, parsed) ? parsed : pppp::SLIDER_PATH_CATMULL;
            ++p;
            next_curve_degree = 0;
            // b-spline degrees need v128
            if (lazer_format && next_curve_type == pppp::SLIDER_PATH_BEZIER && p < end &&
                utils::is_digit(*p)) {
                pppp_int64 degree;
                const char* next = utils::parse_osu_int(p, end, degree);
                if (next == p || degree <= 0) return false;

                next_curve_degree = static_cast<int>(degree);
                p = next;
            }
        }

        if (p >= end || *p != '|') return false;

        ParsedSliderPoint point;
        if (!parse_slider_point(p, end, lazer_format, limit, point)) return false;
        control_points.push_back(point.point);
        p = point.end;

        if (starts_segment) {
            pppp::SliderSegment segment = {current_curve_type, current_curve_degree, segment_point_begin,
                                           control_points.size() - segment_point_begin};
            segments.push_back(segment);
            // the next segment starts at the stored boundary point
            segment_point_begin = control_points.size() - 1;
            has_explicit_segments = true;
            current_curve_type = next_curve_type;
            current_curve_degree = next_curve_degree;
        }
    }

    // everything after the point list is positional
    if (p >= end || *p != ',') return false;
    ++p;

    int slides;
    if (p + 1 < end && utils::is_digit(p[0]) && p[1] == ',') {
        slides = static_cast<int>(p[0] - '0');
        ++p;
    } else {
        const unsigned digits = digit_run8(p, end);
        if (digits >= 1 && digits <= 7) {
            slides = static_cast<int>(swar_parse_u64(p, digits, end));
            p = utils::skip_numeric_space(p + digits, end);
        } else {
            pppp_int64 parsed_slides;
            const char* next = utils::parse_osu_int(p, end, parsed_slides);
            if (next == p) return false;

            slides = static_cast<int>(parsed_slides);
            p = next;
        }
    }
    if (slides > 9000 || (p < end && *p != ',')) return false;

    double length = 0;
    if (p < end) {
        const char* length_begin = p + 1;
        const double limit = slider_length_limit(client);
        const char* next = parse_short_decimal(length_begin, end, length);
        if (!next || (next < end && (*next == 'e' || *next == 'E')) || !(std::fabs(length) <= limit))
            next = utils::parse_osu_double(length_begin, end, length, limit);
        if (next == length_begin || (next < end && *next != ',')) return false;
        p = next;
    }

    nonstd::string_view sound_fields[3];
    const bool editor_tail = end - p == 21 && p[0] == ',' && utils::is_digit(p[1]) && p[2] == '|' &&
                             utils::is_digit(p[3]) && p[4] == ',' && short_edge_sets(p + 5, end) &&
                             p[12] == ',' && short_sample(p + 13);
    if (editor_tail) {
        sound_fields[0] = nonstd::string_view(p + 1, 3);
        sound_fields[1] = nonstd::string_view(p + 5, 7);
        sound_fields[2] = nonstd::string_view(p + 13, 8);
    } else if (p < end) {
        const char* sound_begin = p + 1;
        for (int field = 0; field < 3; ++field) {
            const char* comma = find_byte(',', sound_begin, end);
            sound_fields[field] = nonstd::string_view(sound_begin, static_cast<size_t>(comma - sound_begin));
            if (comma == end) break;
            sound_begin = comma + 1;
        }
    }

    const nonstd::string_view edge_sounds = sound_fields[0];
    const nonstd::string_view edge_sets = sound_fields[1];
    const nonstd::string_view hit_sample = sound_fields[2];
    if (!editor_tail && (!valid_sample(hit_sample, true) || !valid_edge_sets(edge_sets, slides, end)))
        return false;

    // lazer publishes explicit segments only for a mid-list letter or a degree,
    // stable publishes one segment with the last token's type
    if (multi_segment) {
        if (has_explicit_segments || first_curve_degree) {
            pppp::SliderSegment segment = {current_curve_type, current_curve_degree, segment_point_begin,
                                           control_points.size() - segment_point_begin};
            segments.push_back(segment);
        }
    } else {
        pppp::SliderSegment legacy = {current_curve_type, current_curve_degree, segment_point_begin,
                                      control_points.size() - segment_point_begin};
        legacy.type = legacy_curve_type(control_points, legacy.first_point, legacy.point_count, legacy.type);
        segments.push_back(legacy);
    }

    std::vector<unsigned> node_sounds;
    node_sounds.reserve(static_cast<size_t>(std::max(1, slides) + 1));
    {
        const char* sounds = edge_sounds.data();
        const char* sounds_end = sounds + edge_sounds.size();
        while (sounds < sounds_end) {
            unsigned value = 0;
            bool digits = false;
            while (sounds < sounds_end && *sounds >= '0' && *sounds <= '9') {
                value = value * 10u + static_cast<unsigned>(*sounds - '0');
                digits = true;
                ++sounds;
            }
            if (!digits) {
                node_sounds.clear();
                break;
            }
            node_sounds.push_back(value);
            if (sounds < sounds_end) {
                if (*sounds != '|') {
                    node_sounds.clear();
                    break;
                }
                ++sounds;
            }
        }
    }
    // node sounds, one entry per node, head first, padded with the object's
    // hitsound to slides + 1 entries, extra entries kept
    if (node_sounds.size() < static_cast<size_t>(std::max(1, slides) + 1))
        node_sounds.resize(static_cast<size_t>(std::max(1, slides) + 1), object.hitsound);

    // publish the locals into a new slider, no copy
    object.slider = static_cast<int>(beatmap.sliders.size());
    beatmap.sliders.push_back(pppp::Slider());
    pppp::Slider& slider = beatmap.sliders[object.slider];
    slider.slides = std::max(1, slides);
    slider.expected_length = client == pppp::Client::STABLE ? length : std::max(0.0, length);
    // lazer stores the first letter's type, stable the last token's
    slider.curve_type = multi_segment ? first_curve_type : current_curve_type;
    slider.node_sounds.swap(node_sounds);
    slider.control_points.swap(control_points);
    slider.segments.swap(segments);

    // path, lengths, undecimated and events are filled by geometry/events
    return true;
}

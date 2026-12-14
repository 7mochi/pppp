#if defined(PPPP_ENGINE_AVX2)
const size_t BUFFER_PADDING = 128;

inline unsigned first_line_end32(Bytes32 bytes) {
    const unsigned endings = line_end_mask32(bytes);
    return endings ? trailing_zeros(endings) : 32u;
}
#endif

#if defined(PPPP_ENGINE_SSSE3)
const size_t BUFFER_PADDING = 128;

inline unsigned first_line_end32(Bytes32 bytes) {
    const unsigned endings = line_end_mask32(bytes);
    return endings ? trailing_zeros(endings) : 32u;
}
#endif

#if defined(PPPP_ENGINE_NEON)
const size_t BUFFER_PADDING = 128;

inline unsigned first_line_end16(uint8x16_t bytes) {
    const unsigned char positions[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    const uint8x16_t cr = vceqq_u8(bytes, broadcast_byte<'\r'>());
    const uint8x16_t lf = vceqq_u8(bytes, broadcast_byte<'\n'>());
    const uint8x16_t positions_or_end = vbslq_u8(vorrq_u8(cr, lf), vld1q_u8(positions), vdupq_n_u8(16));
    return vminvq_u8(positions_or_end);
}
inline unsigned first_line_end32(Bytes32 bytes) {
    const unsigned first = first_line_end16(bytes.val[0]);
    if (first < 16) return first;
    return 16u + first_line_end16(bytes.val[1]);
}
#endif

inline const char* find_byte(char delimiter, const char* p, const char* end) {
#if defined(PPPP_ENGINE_AVX2)
    const __m256i needle = broadcast_byte(delimiter);
    while (p < end) {
        const unsigned mask = equal_mask32(load32(p), needle);
        const size_t remaining = static_cast<size_t>(end - p);
        if (mask) {
            const unsigned offset = trailing_zeros(mask);
            return offset < remaining ? p + offset : end;
        }
        if (remaining <= 32) return end;
        p += 32;
    }

    return end;
#elif defined(PPPP_ENGINE_NEON)
    const ByteVector needle = broadcast_byte(delimiter);
    while (p < end) {
        const unsigned mask = equal_mask32(load32(p), needle);
        const size_t remaining = static_cast<size_t>(end - p);
        if (mask) {
            const unsigned offset = trailing_zeros(mask);
            return offset < remaining ? p + offset : end;
        }
        if (remaining <= 32) return end;
        p += 32;
    }

    return end;
#elif defined(PPPP_ENGINE_SSE2)
    const __m128i needle = _mm_set1_epi8(delimiter);
    while (end - p >= 16) {
        const __m128i bytes = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        const unsigned mask = static_cast<unsigned>(_mm_movemask_epi8(_mm_cmpeq_epi8(bytes, needle)));
        if (mask) return p + trailing_zeros(mask); // < 16 <= end - p
        p += 16;
    }
#endif

    const char* match = static_cast<const char*>(std::memchr(p, delimiter, static_cast<size_t>(end - p)));
    return match ? match : end;
}

inline const char* find_line_end(const char* p, const char* end) {
    if (p >= end) return end;
#if defined(PPPP_ENGINE_AVX2)
    while (p < end) {
        const unsigned mask = line_end_mask32(load32(p));
        const size_t remaining = static_cast<size_t>(end - p);
        if (mask) {
            const unsigned offset = trailing_zeros(mask);
            return offset < remaining ? p + offset : end;
        }
        if (remaining <= 32) return end;
        p += 32;
    }

    return end;
#elif defined(PPPP_ENGINE_NEON)
    while (p < end) {
        const unsigned offset = first_line_end32(load32(p));
        const size_t remaining = static_cast<size_t>(end - p);
        if (offset < 32) return offset < remaining ? p + offset : end;
        if (remaining <= 32) return end;
        p += 32;
    }

    return end;
#elif defined(PPPP_ENGINE_SSE2)
    const __m128i cr = _mm_set1_epi8('\r'), lf = _mm_set1_epi8('\n');
    while (end - p >= 16) {
        const __m128i bytes = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
        const unsigned mask = static_cast<unsigned>(
            _mm_movemask_epi8(_mm_or_si128(_mm_cmpeq_epi8(bytes, cr), _mm_cmpeq_epi8(bytes, lf))));
        if (mask) return p + trailing_zeros(mask); // < 16 <= end - p
        p += 16;
    }
    if (p == end) return end;
#endif
    while (p < end) {
        const size_t remaining = static_cast<size_t>(end - p);
        const size_t count = remaining < 128 ? remaining : 128;
        const char* lf = static_cast<const char*>(std::memchr(p, '\n', count));
        const char* cr =
            static_cast<const char*>(std::memchr(p, '\r', lf ? static_cast<size_t>(lf - p) : count));
        if (cr) return cr;
        if (lf) return lf;
        p += count;
    }

    return p;
}

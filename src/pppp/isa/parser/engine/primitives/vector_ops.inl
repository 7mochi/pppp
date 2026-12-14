#if defined(_MSC_VER)
#include <intrin.h>
#endif

inline unsigned trailing_zeros(unsigned v) {
#if defined(__GNUC__) || defined(__clang__)
    return v ? static_cast<unsigned>(__builtin_ctz(v)) : 32u;
#elif defined(_MSC_VER)
    unsigned long index;
    return _BitScanForward(&index, v) ? static_cast<unsigned>(index) : 32u;
#else
    unsigned n = 0;
    while (v && n < 32) {
        v >>= 1;
        ++n;
    }
    return n;
#endif
}

inline unsigned trailing_zeros(pppp_uint64 v) {
#if defined(__GNUC__) || defined(__clang__)
    return v ? static_cast<unsigned>(__builtin_ctzll(v)) : 64u;
#elif defined(_MSC_VER)
    unsigned long index;
    if (_BitScanForward(&index, static_cast<unsigned>(v))) return static_cast<unsigned>(index);
    if (_BitScanForward(&index, static_cast<unsigned>(v >> 32))) return 32u + static_cast<unsigned>(index);
    return 64u;
#else
    unsigned n = 0;
    while (v && n < 64) {
        v >>= 1;
        ++n;
    }
    return n;
#endif
}

#if defined(PPPP_ENGINE_AVX2)
typedef __m256i Bytes32;
inline Bytes32 load32(const char* p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p)); }
#if defined(_MSC_VER)
template <unsigned char Value>
inline __m256i broadcast_byte() {
    return _mm256_set1_epi8(static_cast<char>(Value));
}
#else

// A memory broadcast keeps GCC from rebuilding the constant through a general
// register inside loops that contain calls, which spills the vector to an
// unaligned stack slot.
template <unsigned char Value>
inline __m256i broadcast_byte() {
    static const unsigned char value = Value;
    __m256i result;
    __asm__("vpbroadcastb %1, %0" : "=x"(result) : "m"(value));
    return result;
}
#endif
inline __m256i broadcast_byte(unsigned char value) { return _mm256_set1_epi8(static_cast<char>(value)); }

inline unsigned equal_mask32(Bytes32 v, __m256i c) {
    return static_cast<unsigned>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, c)));
}

inline unsigned line_end_mask32(Bytes32 v) {
    const __m256i cr = _mm256_cmpeq_epi8(v, broadcast_byte<'\r'>());
    const __m256i lf = _mm256_cmpeq_epi8(v, broadcast_byte<'\n'>());
    return static_cast<unsigned>(_mm256_movemask_epi8(_mm256_or_si256(cr, lf)));
}

// AVX2 has no unsigned byte comparison: adding 80 maps ASCII digits to
// [-128, -119], below every other byte under a signed comparison.
inline unsigned nondigit_mask32(Bytes32 v) {
    return static_cast<unsigned>(_mm256_movemask_epi8(
        _mm256_cmpgt_epi8(_mm256_add_epi8(v, broadcast_byte<80>()), broadcast_byte<137>())));
}
#endif

#if defined(PPPP_ENGINE_SSSE3)
typedef __m128i ByteVector;
struct Bytes32 {
    __m128i low, high;
};

inline Bytes32 load32(const char* p) {
    Bytes32 result;
    result.low = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
    result.high = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p + 16));
    return result;
}

template <unsigned char Value>
inline ByteVector broadcast_byte() {
    return _mm_set1_epi8(static_cast<char>(Value));
}
inline ByteVector broadcast_byte(unsigned char value) { return _mm_set1_epi8(static_cast<char>(value)); }
inline unsigned byte_mask32(__m128i low, __m128i high) {
    return static_cast<unsigned>(_mm_movemask_epi8(low)) |
           (static_cast<unsigned>(_mm_movemask_epi8(high)) << 16);
}
inline unsigned equal_mask32(Bytes32 v, ByteVector c) {
    return byte_mask32(_mm_cmpeq_epi8(v.low, c), _mm_cmpeq_epi8(v.high, c));
}
inline unsigned line_end_mask32(Bytes32 v) {
    const ByteVector cr = broadcast_byte<'\r'>(), lf = broadcast_byte<'\n'>();
    return byte_mask32(_mm_or_si128(_mm_cmpeq_epi8(v.low, cr), _mm_cmpeq_epi8(v.low, lf)),
                       _mm_or_si128(_mm_cmpeq_epi8(v.high, cr), _mm_cmpeq_epi8(v.high, lf)));
}
inline unsigned nondigit_mask32(Bytes32 v) {
    const ByteVector bias = broadcast_byte<80>(), limit = broadcast_byte<137>();
    return byte_mask32(_mm_cmpgt_epi8(_mm_add_epi8(v.low, bias), limit),
                       _mm_cmpgt_epi8(_mm_add_epi8(v.high, bias), limit));
}
#endif

#if defined(PPPP_ENGINE_NEON)
typedef uint8x16_t ByteVector;
typedef uint8x16x2_t Bytes32;
inline Bytes32 load32(const char* p) {
    Bytes32 result;
    result.val[0] = vld1q_u8(reinterpret_cast<const unsigned char*>(p));
    result.val[1] = vld1q_u8(reinterpret_cast<const unsigned char*>(p + 16));
    return result;
}

template <unsigned char Value>
inline ByteVector broadcast_byte() {
    return vdupq_n_u8(Value);
}
inline ByteVector broadcast_byte(unsigned char value) { return vdupq_n_u8(value); }
inline unsigned byte_mask32(uint8x16_t low, uint8x16_t high) {
    const unsigned char weights[16] = {1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128};
    const uint8x16_t w = vld1q_u8(weights);
    const uint8x16_t pairs = vpaddq_u8(vandq_u8(low, w), vandq_u8(high, w));
    const uint8x16_t fours = vpaddq_u8(pairs, pairs);
    const uint8x16_t eights = vpaddq_u8(fours, fours);
    return vgetq_lane_u32(vreinterpretq_u32_u8(eights), 0);
}

inline unsigned equal_mask32(Bytes32 v, ByteVector c) {
    return byte_mask32(vceqq_u8(v.val[0], c), vceqq_u8(v.val[1], c));
}

inline unsigned line_end_mask32(Bytes32 v) {
    const ByteVector cr = broadcast_byte<'\r'>();
    const ByteVector lf = broadcast_byte<'\n'>();
    return byte_mask32(vorrq_u8(vceqq_u8(v.val[0], cr), vceqq_u8(v.val[0], lf)),
                       vorrq_u8(vceqq_u8(v.val[1], cr), vceqq_u8(v.val[1], lf)));
}

inline pppp_uint64 nibble_mask16(uint8x16_t matches) {
    return static_cast<pppp_uint64>(
        vget_lane_u64(vreinterpret_u64_u8(vshrn_n_u16(vreinterpretq_u16_u8(matches), 4)), 0));
}

inline uint8x16_t nondigit_bytes16(uint8x16_t v) {
    return vcgtq_u8(vsubq_u8(v, vdupq_n_u8('0')), vdupq_n_u8(9));
}

inline unsigned nondigit_mask32(Bytes32 v) {
    return byte_mask32(nondigit_bytes16(v.val[0]), nondigit_bytes16(v.val[1]));
}
#endif

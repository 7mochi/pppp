#ifndef FOSU_ENGINE_PRIMITIVES_DIGIT_GROUPS_H
#define FOSU_ENGINE_PRIMITIVES_DIGIT_GROUPS_H

#include <fosu/engine/primitives/vector_ops.h>
#include <fosu/types.h>

namespace fosu { namespace internal {

#if FOSU_SIMD_SSSE3
    inline __m128i shuffle32(Bytes32 bytes, const u8* indices) {
        const __m128i mask = _mm_loadu_si128(reinterpret_cast<const __m128i*>(indices));
        const __m128i high = _mm_cmpgt_epi8(mask, _mm_set1_epi8(15));
        const __m128i invalid = _mm_set1_epi8(static_cast<char>(0x80));
        return _mm_or_si128(_mm_shuffle_epi8(bytes.low, _mm_or_si128(mask, _mm_and_si128(high, invalid))),
                            _mm_shuffle_epi8(bytes.high, _mm_or_si128(mask, _mm_andnot_si128(high, invalid))));
    }
    inline __m128i decimal_groups(__m128i digits) {
        const __m128i pairs = _mm_setr_epi8(10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1);
        const __m128i words = _mm_setr_epi16(100, 1, 100, 1, 100, 1, 100, 1);
        return _mm_madd_epi16(_mm_maddubs_epi16(digits, pairs), words);
    }
#elif FOSU_SIMD_NEON
    // Four right-aligned groups of four decimal digits, independently converted.
    inline uint32x4_t decimal_groups(uint8x16_t digits) {
        const u8 pairs[16] = {10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1};
        const u16 words[8] = {100, 1, 100, 1, 100, 1, 100, 1};
        return vpaddlq_u16(vmulq_u16(vpaddlq_u8(vmulq_u8(digits, vld1q_u8(pairs))), vld1q_u16(words)));
    }
#endif

}} // namespace fosu::internal

#endif

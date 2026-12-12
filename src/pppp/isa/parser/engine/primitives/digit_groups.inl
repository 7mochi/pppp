#if defined(PPPP_ENGINE_SSSE3)
inline __m128i decimal_groups(__m128i digits) {
    const __m128i pairs = _mm_setr_epi8(10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1);
    const __m128i words = _mm_setr_epi16(100, 1, 100, 1, 100, 1, 100, 1);
    return _mm_madd_epi16(_mm_maddubs_epi16(digits, pairs), words);
}
#endif

#if defined(PPPP_ENGINE_NEON)
// four right-aligned groups of four decimal digits, converted independently
inline uint32x4_t decimal_groups(uint8x16_t digits) {
    const unsigned char pairs[16] = {10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1};
    const unsigned short words[8] = {100, 1, 100, 1, 100, 1, 100, 1};
    return vpaddlq_u16(vmulq_u16(vpaddlq_u8(vmulq_u8(digits, vld1q_u8(pairs))), vld1q_u16(words)));
}
#endif

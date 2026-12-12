#if defined(PPPP_ENGINE_NEON)
// four right-aligned groups of four decimal digits, converted independently
inline uint32x4_t decimal_groups(uint8x16_t digits) {
    const unsigned char pairs[16] = {10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1};
    const unsigned short words[8] = {100, 1, 100, 1, 100, 1, 100, 1};
    return vpaddlq_u16(vmulq_u16(vpaddlq_u8(vmulq_u8(digits, vld1q_u8(pairs))), vld1q_u16(words)));
}
#endif

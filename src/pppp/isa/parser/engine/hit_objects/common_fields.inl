#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
// fixed-time passes decode the whole prefix with one vector classify and a
// shuffle/madd chain, any other shape falls back to the scalar path,
// HitObjectParseConstants defines the prefix masks and slider-point weights

const unsigned N_PREFIX_VARIANTS = 3 * 3 * 10 * 3;

#if defined(PPPP_ENGINE_AVX2)
struct HitObjectParseConstants {
    __m256i comma, zero;
    __m128i pair_weights, word_weights;
    HitObjectParseConstants()
        : comma(broadcast_byte(',')),
          zero(broadcast_byte('0')),
          pair_weights(_mm_setr_epi8(10, 1, 10, 1, 10, 1, 10, 1, 0, 0, 0, 0, 0, 0, 0, 0)),
          word_weights(_mm_setr_epi16(100, 1, 100, 1, 0, 0, 0, 0)) {}
};
#elif defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
struct HitObjectParseConstants {
    ByteVector comma, zero;
#if defined(PPPP_ENGINE_SSSE3)
    __m128i pair_weights, word_weights;
#endif
    HitObjectParseConstants()
        : comma(broadcast_byte(',')),
          zero(broadcast_byte('0'))
#if defined(PPPP_ENGINE_SSSE3)
          ,
          pair_weights(_mm_setr_epi8(10, 1, 10, 1, 10, 1, 10, 1, 0, 0, 0, 0, 0, 0, 0, 0)),
          word_weights(_mm_setr_epi16(100, 1, 100, 1, 0, 0, 0, 0))
#endif
    {
    }
};
#endif

static const HitObjectParseConstants HIT_OBJECT_CONSTANTS;

#if defined(PPPP_ENGINE_AVX2)

// one entry per (len_x, len_y, len_time, len_type, len_hit_sound), perm
// maps field dwords to their lane, shuf writes digits at fixed offsets with
// 0x80 lanes zero, entries need 64-byte alignment for _mm256_load_si256
struct __attribute__((aligned(64))) LaneMasks {
    int perm[8];
    signed char shuf[32];
};

// find_or_add_word, a free function for the entry and its per-lane counts
inline int lane_mask_find_or_add_word(LaneMasks& lm, int* used, int word, int lane) {
    for (int i = 0; i < used[lane]; ++i)
        if (lm.perm[lane * 4 + i] == word) return i;
    if (used[lane] == 4) return -1;
    const int slot = used[lane]++;
    lm.perm[lane * 4 + slot] = word;
    return slot;
}

// make_lane_masks, built once at first use, the abort is table-generator insurance
inline void make_lane_masks(LaneMasks* out) {
    for (int lx = 1; lx <= 3; ++lx) {
        for (int ly = 1; ly <= 3; ++ly) {
            for (int lt = 1; lt <= 10; ++lt) {
                for (int lty = 1; lty <= 3; ++lty) {
                    for (int lhs = 1; lhs <= 2; ++lhs) {
                        const int p0 = lx;
                        const int p1 = p0 + 1 + ly;
                        const int p2 = p1 + 1 + lt;
                        const int p3 = p2 + 1 + lty;
                        const int index =
                            ((((lx - 1) * 3 + (ly - 1)) * 10 + (lt - 1)) * 3 + (lty - 1)) * 2 + lhs - 1;

                        int src[32];
                        for (int i = 0; i < 32; ++i) src[i] = -1;
                        for (int i = 0; i < lx; ++i) src[4 - lx + i] = i;
                        for (int i = 0; i < ly; ++i) src[8 - ly + i] = p0 + 1 + i;
                        for (int i = 0; i < lty; ++i) src[12 - lty + i] = p2 + 1 + i;
                        for (int i = 0; i < lt; ++i) src[32 - lt + i] = p1 + 1 + i;

                        LaneMasks& lm = out[index];
                        for (int i = 0; i < 8; ++i) lm.perm[i] = -1;
                        int used[2] = {0, 0};
                        // each 128-bit lane gathers four source dwords before the byte shuffle
                        for (int b = 0; b < 32; ++b)
                            if (src[b] >= 0 && lane_mask_find_or_add_word(lm, used, src[b] / 4, b / 16) < 0)
                                std::abort();

                        // hitSound in the low lane where possible, otherwise spare high-lane
                        // space, each digit has its decimal weight
                        for (int i = 0; i < lhs; ++i) {
                            const int source = p3 + 1 + i;
                            if (lane_mask_find_or_add_word(lm, used, source / 4, 0) >= 0) {
                                src[16 - lhs + i] = source;
                            } else {
                                if (lane_mask_find_or_add_word(lm, used, source / 4, 1) < 0) std::abort();
                                src[20 - lhs + i] = source;
                            }
                        }

                        for (int b = 0; b < 32; ++b) {
                            if (src[b] < 0) {
                                lm.shuf[b] = static_cast<signed char>(0x80);
                                continue;
                            }
                            const int dw = src[b] / 4;
                            const int off = src[b] % 4;
                            const int slot = lane_mask_find_or_add_word(lm, used, dw, b / 16);
                            lm.shuf[b] = static_cast<signed char>(slot * 4 + off);
                        }
                        for (int i = 0; i < 8; ++i)
                            if (lm.perm[i] < 0) lm.perm[i] = 0;
                    }
                }
            }
        }
    }
}

struct LaneMaskTable {
    LaneMasks entries[N_PREFIX_VARIANTS * 2];
    LaneMaskTable() { make_lane_masks(entries); }
};
static const LaneMaskTable LANE_MASK_TABLE;
static const LaneMasks (&LANE_MASKS)[N_PREFIX_VARIANTS * 2] = LANE_MASK_TABLE.entries;

#elif defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
// Byte indices address both 16-byte input registers (NEON TBL or two SSSE3 shuffles).
// Each prefix shape occupies 32 bytes instead of AVX2's 64.
// The first shuffle decodes x, y, type and hitSound; the second decodes time.
// SSSE3 additionally stores the precomputed high-register mask (48 bytes per shape).
struct __attribute__((aligned(32))) PrefixShuffle {
    unsigned char bytes[32];
#if defined(PPPP_ENGINE_SSSE3)
    unsigned char high[16];
#endif
};

// make_prefix_shuffles, built once at first use, 255 maps to zero in vqtbl2q_u8
inline void make_prefix_shuffles(PrefixShuffle* out) {
    for (int x = 1; x <= 3; ++x) {
        for (int y = 1; y <= 3; ++y) {
            for (int t = 1; t <= 10; ++t) {
                for (int type = 1; type <= 3; ++type) {
                    for (int sound = 1; sound <= 2; ++sound) {
                        PrefixShuffle& m =
                            out[((((x - 1) * 3 + y - 1) * 10 + t - 1) * 3 + type - 1) * 2 + sound - 1];
                        for (int i = 0; i < 32; ++i) m.bytes[i] = 255;
                        for (int i = 0; i < x; ++i) m.bytes[4 - x + i] = static_cast<unsigned char>(i);
                        for (int i = 0; i < y; ++i)
                            m.bytes[8 - y + i] = static_cast<unsigned char>(x + 1 + i);
                        for (int i = 0; i < type; ++i)
                            m.bytes[12 - type + i] = static_cast<unsigned char>(x + y + t + 3 + i);
                        for (int i = 0; i < t; ++i)
                            m.bytes[32 - t + i] = static_cast<unsigned char>(x + y + 2 + i);
                        for (int i = 0; i < sound; ++i)
                            m.bytes[16 - sound + i] = static_cast<unsigned char>(x + y + t + type + 4 + i);
#if defined(PPPP_ENGINE_SSSE3)
                        for (int i = 0; i < 16; ++i) {
                            const unsigned char index = m.bytes[i];
                            m.high[i] =
                                index >= 16 && index < 32 ? static_cast<unsigned char>(index - 16) : 255;
                            m.bytes[i] = index < 16 ? index : 255;
                        }
#endif
                    }
                }
            }
        }
    }
}

struct PrefixShuffleTable {
    PrefixShuffle entries[N_PREFIX_VARIANTS * 2];
    PrefixShuffleTable() { make_prefix_shuffles(entries); }
};
static const PrefixShuffleTable PREFIX_SHUFFLE_TABLE;
static const PrefixShuffle (&PREFIX_SHUFFLES)[N_PREFIX_VARIANTS * 2] = PREFIX_SHUFFLE_TABLE.entries;

#endif

// prefix shapes for one time width, keyed by the comma bits of the first eight
// bytes, each entry precomputes the one-digit type and hitSound case, x == 0
// marks any other key
struct PrefixLayout {
    unsigned char x, y, common_end;
    unsigned short common_index;
    unsigned common_delimiters;
};

template <unsigned TimeDigits>
inline void make_prefix_layouts(PrefixLayout* out) {
    for (unsigned i = 0; i < 256; ++i) {
        out[i].x = 0;
        out[i].y = 0;
        out[i].common_end = 0;
        out[i].common_index = 0;
        out[i].common_delimiters = 0;
    }
    for (unsigned x = 1; x <= 3; ++x) {
        for (unsigned y = 1; y <= 3; ++y) {
            const unsigned type_at = x + y + TimeDigits + 3;
            const unsigned delimiters = (1u << x) | (1u << (x + y + 1)) | (1u << (type_at - 1)) |
                                        (1u << (type_at + 1)) | (1u << (type_at + 3));
            // the byte after hitSound may be a line ending, so it is outside the key
            if (type_at + 3 < 8) continue;
            PrefixLayout& layout = out[delimiters & 0xff];
            layout.x = static_cast<unsigned char>(x);
            layout.y = static_cast<unsigned char>(y);
            layout.common_end = static_cast<unsigned char>(type_at + 3);
            layout.common_index =
                static_cast<unsigned short>((((x - 1) * 3 + y - 1) * 10 + TimeDigits - 1) * 3 * 2);
            layout.common_delimiters = delimiters;
        }
    }
}

template <unsigned TimeDigits>
struct PrefixLayoutTable {
    PrefixLayout entries[256];
    PrefixLayoutTable() { make_prefix_layouts<TimeDigits>(entries); }
};

template <unsigned TimeDigits>
inline const PrefixLayout* PREFIX_LAYOUTS() {
    static const PrefixLayoutTable<TimeDigits> table;
    return table.entries;
}

#endif // PPPP_ENGINE_AVX2 || PPPP_ENGINE_NEON

// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/isa/cpu_features.h"

namespace pppp { namespace isa {
    // The instruction-set feature bits. A component's implementation declares
    // the sets it needs with `required_instruction_sets()`; the available list
    // checks them against the mask of `detect_supported_architectures()`.
    // This is the `simdjson::instruction_map` pattern.
    enum InstructionSet {
        SSE2 = 1u << 0,
        SSSE3 = 1u << 1,
        AVX = 1u << 2,
        AVX2 = 1u << 3,
        AVX512 = 1u << 4,
        NEON = 1u << 5
    };

    // The sets the current CPU and OS can run, as a bitmask. The predicates
    // already fold in the operating-system checks: XGETBV for the AVX and
    // AVX-512 register states, `IsProcessorFeaturePresent` for SSE2 on 32-bit
    // Windows, and HWCAP for NEON.
    inline unsigned detect_supported_architectures(const CpuFeatures& f) {
        unsigned sets = 0;
        if (supports_sse2(f)) sets |= SSE2;
        if (supports_sse2(f) && cpu_has_ssse3(f)) sets |= SSSE3;
        if (supports_avx(f)) sets |= AVX;
        if (supports_avx2(f)) sets |= AVX2;
        if (supports_avx512(f)) sets |= AVX512;
        if (supports_neon()) sets |= NEON;
        return sets;
    }
}} // namespace pppp::isa

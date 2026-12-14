#pragma once

namespace pppp {
    /// The instruction-set implementation selected at runtime.
    struct EngineKind {
        enum Value { SCALAR = 0, AVX2, NEON, SSE2, SSSE3, AVX, AVX512 };
    };

    /// Returns the instruction-set implementation used by the parser.
    EngineKind::Value parser_backend();

    /// Returns the instruction-set implementation used by difficulty math.
    EngineKind::Value math_backend();
} // namespace pppp

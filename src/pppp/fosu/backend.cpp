#include "pppp/backend.h"

#include <fosu/engine/runtime/loader.h>

namespace pppp {
    namespace internal = ::fosu::internal;

    EngineKind::Value backend() {
        switch (internal::selected_engine()->kind) {
        case fosu::EngineKind::Scalar: return EngineKind::SCALAR;
        case fosu::EngineKind::Avx2: return EngineKind::AVX2;
        case fosu::EngineKind::Neon: return EngineKind::NEON;
        case fosu::EngineKind::Sse2: return EngineKind::SSE2;
        case fosu::EngineKind::Ssse3: return EngineKind::SSSE3;
        }
        return EngineKind::SCALAR;
    }
} // namespace pppp

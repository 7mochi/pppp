#include "pppp/isa/instruction_set.h"
#include "pppp/isa/math/engine.h"

#define PPPP_ENGINE_NS avx
#define PPPP_ENGINE_AVX

#include "engine/kernels.inl"

namespace pppp { namespace isa { namespace math {
    static unsigned avx_required_instruction_sets() { return isa::AVX | isa::SSE2; }
    static bool avx_supported_by_runtime_system() { return isa::supports_avx(isa::detect_cpu_features()); }

    const Implementation& avx_implementation() {
        static const Implementation impl = {EngineKind::AVX,
                                            "avx",
                                            &avx_required_instruction_sets,
                                            &avx_supported_by_runtime_system,
                                            &avx::logistic_sum,
                                            &avx::harmonic_sum,
                                            4};
        return impl;
    }
}}} // namespace pppp::isa::math

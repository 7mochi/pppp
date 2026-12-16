#include "pppp/isa/instruction_set.h"
#include "pppp/isa/math/engine.h"

#define PPPP_ENGINE_NS avx512
#define PPPP_ENGINE_AVX512

#include "engine/kernels.inl"

namespace pppp { namespace isa { namespace math {
    static unsigned avx512_required_instruction_sets() { return isa::AVX512 | isa::AVX | isa::SSE2; }
    static bool avx512_supported_by_runtime_system() {
        return isa::supports_avx512(isa::detect_cpu_features());
    }

    const Implementation& avx512_implementation() {
        static const Implementation impl = {EngineKind::AVX512,
                                            "avx512",
                                            &avx512_required_instruction_sets,
                                            &avx512_supported_by_runtime_system,
                                            &avx512::logistic_sum,
                                            &avx512::harmonic_sum,
                                            8};
        return impl;
    }
}}} // namespace pppp::isa::math

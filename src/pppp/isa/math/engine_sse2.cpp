#include "pppp/isa/instruction_set.h"
#include "pppp/isa/math/engine.h"

#define PPPP_ENGINE_NS sse2
#define PPPP_ENGINE_SSE2

#include "engine/kernels.inl"

namespace pppp { namespace isa { namespace math {
    static unsigned sse2_required_instruction_sets() { return isa::SSE2; }
    static bool sse2_supported_by_runtime_system() { return isa::supports_sse2(isa::detect_cpu_features()); }

    const Implementation& sse2_implementation() {
        static const Implementation impl = {EngineKind::SSE2,
                                            "sse2",
                                            &sse2_required_instruction_sets,
                                            &sse2_supported_by_runtime_system,
                                            &sse2::logistic_sum,
                                            &sse2::harmonic_sum,
                                            2};
        return impl;
    }
}}} // namespace pppp::isa::math

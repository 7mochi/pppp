#if defined(__aarch64__) || defined(_M_ARM64)

#include "pppp/isa/instruction_set.h"
#include "pppp/isa/math/engine.h"

#define PPPP_ENGINE_NS neon
#define PPPP_ENGINE_NEON

#include "engine/kernels.inl"

namespace pppp { namespace isa { namespace math {
    static unsigned neon_required_instruction_sets() { return isa::NEON; }
    static bool neon_supported_by_runtime_system() { return isa::supports_neon(); }

    const Implementation& neon_implementation() {
        static const Implementation impl = {EngineKind::NEON,
                                            "neon",
                                            &neon_required_instruction_sets,
                                            &neon_supported_by_runtime_system,
                                            &neon::logistic_sum,
                                            &neon::harmonic_sum,
                                            2};
        return impl;
    }
}}} // namespace pppp::isa::math
#endif

#include "pppp/isa/math/engine.h"

#define PPPP_ENGINE_NS scalar
#define PPPP_ENGINE_SCALAR

#include "engine/kernels.inl"

namespace pppp { namespace isa { namespace math {
    static unsigned scalar_required_instruction_sets() { return 0; }
    static bool scalar_supported_by_runtime_system() { return true; }

    const Implementation& scalar_implementation() {
        static const Implementation impl = {EngineKind::SCALAR,
                                            "scalar",
                                            &scalar_required_instruction_sets,
                                            &scalar_supported_by_runtime_system,
                                            &scalar::logistic_sum,
                                            &scalar::harmonic_sum,
                                            1};
        return impl;
    }
}}} // namespace pppp::isa::math

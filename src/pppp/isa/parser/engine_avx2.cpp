#include "pppp/isa/instruction_set.h"
#include "pppp/isa/parser/engine.h"

#define PPPP_ENGINE_NS avx2
#define PPPP_ENGINE_SSE2
#define PPPP_ENGINE_AVX2

#include "engine/parse_document.inl"

namespace pppp { namespace isa { namespace parser {
    static unsigned avx2_required_instruction_sets() { return isa::AVX2; }
    static bool avx2_supported_by_runtime_system() { return isa::supports_avx2(isa::detect_cpu_features()); }

    const Implementation& avx2_implementation() {
        static const Implementation impl = {EngineKind::AVX2, "avx2", &avx2_required_instruction_sets,
                                            &avx2_supported_by_runtime_system, &avx2::parse_document};
        return impl;
    }
}}} // namespace pppp::isa::parser

#include "pppp/isa/instruction_set.h"
#include "pppp/isa/parser/engine.h"

#define PPPP_ENGINE_NS ssse3
#define PPPP_ENGINE_SSE2
#define PPPP_ENGINE_SSSE3

#include "engine/parse_document.inl"

namespace pppp { namespace isa { namespace parser {
    static unsigned ssse3_required_instruction_sets() { return isa::SSSE3; }
    static bool ssse3_supported_by_runtime_system() {
        return isa::supports_sse2(isa::detect_cpu_features()) &&
               isa::cpu_has_ssse3(isa::detect_cpu_features());
    }

    const Implementation& ssse3_implementation() {
        static const Implementation impl = {EngineKind::SSSE3, "ssse3", &ssse3_required_instruction_sets,
                                            &ssse3_supported_by_runtime_system, &ssse3::parse_document};
        return impl;
    }
}}} // namespace pppp::isa::parser

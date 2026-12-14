#if defined(__aarch64__) || defined(_M_ARM64)

#include "pppp/isa/instruction_set.h"
#include "pppp/isa/parser/engine.h"

#define PPPP_ENGINE_NS neon
#define PPPP_ENGINE_NEON

#include "engine/parse_document.inl"

namespace pppp { namespace isa { namespace parser {
    static unsigned neon_required_instruction_sets() { return isa::NEON; }
    static bool neon_supported_by_runtime_system() { return isa::supports_neon(); }

    const Implementation& neon_implementation() {
        static const Implementation impl = {EngineKind::NEON, "neon", &neon_required_instruction_sets,
                                            &neon_supported_by_runtime_system, &neon::parse_document};
        return impl;
    }
}}} // namespace pppp::isa::parser
#endif

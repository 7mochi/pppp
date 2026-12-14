#include "pppp/isa/parser/engine.h"

#define PPPP_ENGINE_NS scalar

#include "engine/parse_document.inl"

namespace pppp { namespace isa { namespace parser {
    static unsigned scalar_required_instruction_sets() { return 0; }
    static bool scalar_supported_by_runtime_system() { return true; }

    const Implementation& scalar_implementation() {
        static const Implementation impl = {EngineKind::SCALAR, "scalar", &scalar_required_instruction_sets,
                                            &scalar_supported_by_runtime_system, &scalar::parse_document};
        return impl;
    }
}}} // namespace pppp::isa::parser

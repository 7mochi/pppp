#pragma once

#include "pppp/backend.h"
#include "pppp/beatmap.h"
#include "pppp/isa/implementation.h"
#include "pppp/status.h"

#include <cstddef>

namespace pppp { namespace isa { namespace parser {
    struct Implementation {
        EngineKind::Value kind;
        const char* name;
        unsigned (*required_instruction_sets)();
        bool (*supported_by_runtime_system)();
        Status (*parse_document)(const char* data, size_t size, pppp::Client::Value client,
                                 pppp::Beatmap& out);
    };

    const Implementation& scalar_implementation();
#if defined(PPPP_PARSER_SSE2)
    const Implementation& sse2_implementation();
#endif
#if defined(PPPP_PARSER_SSSE3)
    const Implementation& ssse3_implementation();
#endif
#if defined(PPPP_PARSER_AVX2)
    const Implementation& avx2_implementation();
#endif
#if defined(PPPP_PARSER_NEON)
    const Implementation& neon_implementation();
#endif

    const isa::AvailableImplementationList<Implementation>& get_available_implementations();

    const Implementation*& get_active_implementation();

    void force_for_tests(EngineKind::Value kind);

    size_t compiled_engine_count();
    const Implementation& compiled_engine_at(size_t index);
}}} // namespace pppp::isa::parser

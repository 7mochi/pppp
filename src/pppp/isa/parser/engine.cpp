#include "engine.h"

namespace pppp { namespace isa { namespace parser {
    namespace {
        const Implementation* const implementations[] = {
#if defined(PPPP_PARSER_AVX2)
            &avx2_implementation(),
#endif
#if defined(PPPP_PARSER_SSSE3)
            &ssse3_implementation(),
#endif
#if defined(PPPP_PARSER_SSE2)
            &sse2_implementation(),
#endif
#if defined(PPPP_PARSER_NEON)
            &neon_implementation(),
#endif
            &scalar_implementation(),
        };
        const size_t implementation_count = sizeof(implementations) / sizeof(implementations[0]);

        EngineDispatch<Implementation> parser_dispatch(implementations, implementation_count,
                                                       scalar_implementation());
    } // namespace

    const AvailableImplementationList<Implementation>& get_available_implementations() {
        return parser_dispatch.available();
    }

    const Implementation*& get_active_implementation() { return parser_dispatch.active(); }

    void force_for_tests(EngineKind::Value kind) { parser_dispatch.force(kind, scalar_implementation()); }

    size_t compiled_engine_count() { return get_available_implementations().size(); }

    const Implementation& compiled_engine_at(size_t index) {
        return get_available_implementations().at(index);
    }
}}} // namespace pppp::isa::parser

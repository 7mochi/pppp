#include "pppp/isa/math/engine.h"

#include <cstdlib>
#include <cstring>

namespace pppp { namespace isa { namespace math {
    namespace {
        const Implementation* const implementations[] = {
#if defined(PPPP_MATH_AVX512)
            &avx512_implementation(),
#endif
#if defined(PPPP_MATH_AVX)
            &avx_implementation(),
#endif
#if defined(PPPP_MATH_SSSE3)
            &ssse3_implementation(),
#endif
#if defined(PPPP_MATH_SSE2)
            &sse2_implementation(),
#endif
#if defined(PPPP_MATH_NEON)
            &neon_implementation(),
#endif
            &scalar_implementation(),
        };
        const size_t implementation_count = sizeof(implementations) / sizeof(implementations[0]);

        const Implementation* choose_harmonic(const Implementation* ceiling,
                                              const AvailableImplementationList<Implementation>& available) {
            bool reached_ceiling = false;
            for (size_t i = 0; i < available.size(); ++i) {
                const Implementation& impl = available.at(i);
                if (&impl == ceiling) reached_ceiling = true;
                if (!reached_ceiling) continue;
                if (impl.harmonic && impl.supported_by_runtime_system()) return &impl;
            }

            return 0;
        }

        struct MathDispatch {
            EngineDispatch<Implementation> base;
            const Implementation* harmonic;
            bool reuse;

            MathDispatch()
                : base(implementations, implementation_count, scalar_implementation()),
                  harmonic(0),
                  reuse(false) {
#ifdef PPPP_LOGISTIC_BINARY64
                const char* reuse_request = std::getenv("PPPP_LOGISTIC_REUSE");
                reuse = !reuse_request || std::strcmp(reuse_request, "0") != 0;
#endif
                harmonic = choose_harmonic(base.active(), base.available());
            }
        };

        MathDispatch math_dispatch;

    } // namespace

    const AvailableImplementationList<Implementation>& get_available_implementations() {
        return math_dispatch.base.available();
    }

    const Implementation*& get_active_implementation() { return math_dispatch.base.active(); }

    const Implementation*& get_active_harmonic_implementation() { return math_dispatch.harmonic; }

    void force_for_tests(EngineKind::Value kind) {
        math_dispatch.base.force(kind, scalar_implementation());
        math_dispatch.harmonic = choose_harmonic(math_dispatch.base.active(), math_dispatch.base.available());
    }

    size_t compiled_engine_count() { return get_available_implementations().size(); }

    const Implementation& compiled_engine_at(size_t index) {
        return get_available_implementations().at(index);
    }

    void set_reuse_for_tests(bool enabled) { math_dispatch.reuse = enabled; }

    bool reuse_enabled() { return math_dispatch.reuse; }
}}} // namespace pppp::isa::math

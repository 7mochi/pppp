#pragma once

#include "pppp/backend.h"
#include "pppp/isa/implementation.h"

#include <cstddef>
#include <vector>

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) ||                                        \
    (defined(_M_IX86_FP) && _M_IX86_FP >= 2) || (defined(__aarch64__) && !defined(_M_ARM64EC)) ||            \
    (defined(_M_ARM64) && !defined(_M_ARM64EC))
#define PPPP_LOGISTIC_BINARY64
#endif

namespace pppp { namespace isa { namespace math {
    typedef void (*HarmonicKernel)(const std::vector<double>&, const std::vector<double>&, size_t, double&,
                                   double&);
    typedef double (*LogisticKernel)(const std::vector<double>&, double, double, double, double, size_t,
                                     double, double*);

    struct Implementation {
        EngineKind::Value kind;
        const char* name;
        unsigned (*required_instruction_sets)();
        bool (*supported_by_runtime_system)();
        LogisticKernel logistic;
        HarmonicKernel harmonic;
        size_t width;
    };

    const Implementation& scalar_implementation();
#if defined(PPPP_MATH_SSE2)
    const Implementation& sse2_implementation();
#endif
#if defined(PPPP_MATH_SSSE3)
    const Implementation& ssse3_implementation();
#endif
#if defined(PPPP_MATH_AVX)
    const Implementation& avx_implementation();
#endif
#if defined(PPPP_MATH_AVX512)
    const Implementation& avx512_implementation();
#endif
#if defined(PPPP_MATH_NEON)
    const Implementation& neon_implementation();
#endif

    const AvailableImplementationList<Implementation>& get_available_implementations();

    const Implementation*& get_active_implementation();

    const Implementation*& get_active_harmonic_implementation();

    void force_for_tests(EngineKind::Value kind);

    size_t compiled_engine_count();
    const Implementation& compiled_engine_at(size_t index);

    void set_reuse_for_tests(bool enabled);

    bool reuse_enabled();
}}} // namespace pppp::isa::math

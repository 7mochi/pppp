// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/utils/logistic_sum.h"
#include "pppp/utils/harmonic_sum.h"
#include "pppp/utils/difficulty_calculation_utils.h"
#include "pppp/utils/linq/csharp.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fosu/engine/runtime/sse_support.h>

// Preserve the original x87 scalar path when the baseline does not require SSE2.
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || \
    (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#define PPPP_LOGISTIC_BINARY64
#endif

namespace pppp { namespace utils {
    typedef void (*HarmonicKernel)(const std::vector<double>&, const std::vector<double>&, size_t, double&, double&);
    typedef double (*LogisticKernel)(const std::vector<double>&, double, double, double, double,
                                    size_t, double, double*);

#if defined(PPPP_MATH_SSE2)
    void harmonic_sum_sse2(const std::vector<double>&, const std::vector<double>&, size_t, double&, double&);
    double logistic_sum_sse2(const std::vector<double>&, double, double, double, double, size_t, double, double*);
#endif

#if defined(PPPP_MATH_AVX)
    void harmonic_sum_avx(const std::vector<double>&, const std::vector<double>&, size_t, double&, double&);
    double logistic_sum_avx(const std::vector<double>&, double, double, double, double, size_t, double, double*);
#endif

#if defined(PPPP_MATH_AVX512)
    double logistic_sum_avx512(const std::vector<double>&, double, double, double, double, size_t, double, double*);
#endif

    namespace {
        double logistic_sum_scalar(const std::vector<double>& values, double normalization, double midpoint,
                                   double multiplier, double max_value, size_t i, double sum, double* prefix_sum) {
#ifdef PPPP_LOGISTIC_BINARY64
            for (; i < values.size(); i++) {
                sum += max_value / (1.0 + std::exp(multiplier * (midpoint - values[i] / normalization)));
            }
            if (prefix_sum) {
                *prefix_sum = sum;
            }
            return sum;
#else
            (void)i;
            (void)sum;
            (void)prefix_sum;
            return linq::from(values).sum(linq::bind(&logistic, linq::_1 / normalization, midpoint,
                                                    multiplier, max_value));
#endif
        }

        struct MathDispatch {
            LogisticKernel kernel;
            HarmonicKernel harmonic_kernel;
            const char* harmonic_name;
            const char* harmonic_requested;
            const char* name;
            const char* requested;
            const fosu_dispatch::CpuFeatures features;
            const bool sse2_supported;
            size_t width;
            bool reuse;

            MathDispatch() : kernel(logistic_sum_scalar), harmonic_kernel(0), harmonic_name("scalar"),
                             harmonic_requested("auto"), name("scalar"), requested("auto"),
                             features(fosu_dispatch::detect_cpu_features()),
                             sse2_supported(fosu_dispatch::host_supports_sse2(features)), width(1), reuse(false) {
#ifdef PPPP_LOGISTIC_BINARY64
                const char* reuse_request = std::getenv("PPPP_LOGISTIC_REUSE");
                reuse = reuse_request && std::strcmp(reuse_request, "1") == 0;
#endif
                const char* harmonic_request = std::getenv("PPPP_HARMONIC_ISA");
                if (harmonic_request && *harmonic_request) {
                    if (std::strcmp(harmonic_request, "scalar") == 0) {
                        harmonic_requested = "scalar";
                    } else if (std::strcmp(harmonic_request, "sse2") == 0) {
                        harmonic_requested = "sse2";
#if defined(PPPP_MATH_SSE2)
                        if (sse2_supported) {
                            harmonic_kernel = harmonic_sum_sse2;
                            harmonic_name = "sse2";
                        }
#endif
                    } else if (std::strcmp(harmonic_request, "avx") == 0) {
                        harmonic_requested = "avx";
#if defined(PPPP_MATH_AVX)
                        if (sse2_supported && fosu_dispatch::supports_avx(features)) {
                            harmonic_kernel = harmonic_sum_avx;
                            harmonic_name = "avx";
                        }
#endif
                    } else if (std::strcmp(harmonic_request, "auto") != 0) {
                        harmonic_requested = "invalid (using auto)";
                    }
                }

                const char* request = std::getenv("PPPP_MATH_ISA");
                if (request && *request) {
                    if (std::strcmp(request, "scalar") == 0) {
                        requested = "scalar";
                        return;
                    }
                    if (std::strcmp(request, "sse2") == 0) {
                        requested = "sse2";
                    } else if (std::strcmp(request, "avx") == 0) {
                        requested = "avx";
                    } else if (std::strcmp(request, "avx512") == 0) {
                        requested = "avx512";
                    } else if (std::strcmp(request, "auto") != 0) {
                        requested = "invalid (using auto)";
                    }
                }
#if defined(PPPP_MATH_SSE2)
                if (sse2_supported) {
                    kernel = logistic_sum_sse2;
                    width = 2;
                    name = "sse2";
                }
#endif
#if defined(PPPP_MATH_AVX)
                // AVX is experimental: SSE2 remains the measured default for now.
                if (std::strcmp(requested, "avx") == 0 && sse2_supported &&
                    fosu_dispatch::supports_avx(features)) {
                    kernel = logistic_sum_avx;
                    width = 4;
                    name = "avx";
                }
#endif
#if defined(PPPP_MATH_AVX512)
                if (std::strcmp(requested, "avx512") == 0 && fosu_dispatch::supports_avx512_kernel(features)) {
                    kernel = logistic_sum_avx512;
                    width = 8;
                    name = "avx512";
                }
#endif
            }
        };

        // Select once, before any calculations. Overrides are process-level, not per-call.
        const MathDispatch math_dispatch;
    } // namespace

    double logistic_sum(const std::vector<double>& values, double normalization, double midpoint,
                        double multiplier, double max_value) {
        return math_dispatch.kernel(values, normalization, midpoint, multiplier, max_value, 0, 0.0, 0);
    }

    double IncrementalLogisticSum::calculate(const std::vector<double>& values, double norm, double mid,
                                               double scale, double maximum) {
        if (!math_dispatch.reuse) {
            return logistic_sum(values, norm, mid, scale, maximum);
        }

        if (normalization != norm || midpoint != mid || multiplier != scale || max_value != maximum ||
            count > values.size() || norm == 0.0) {
            normalization = norm;
            midpoint = mid;
            multiplier = scale;
            max_value = maximum;
            count = 0;
            prefix_sum = 0.0;
            result = 0.0;
        }

        if (count != values.size()) {
            // An earlier scalar tail may become a packed group. Recalculate it rather than reusing it.
            size_t start = count - count % math_dispatch.width;
            result = math_dispatch.kernel(values, norm, mid, scale, maximum, start, prefix_sum, &prefix_sum);
            count = values.size();
        }
        return result;
    }

    bool try_harmonic_sum(const std::vector<double>& values, const std::vector<double>& weights,
                          size_t summed_weights, double& difficulty, double& weight_sum) {
        if (!math_dispatch.harmonic_kernel) {
            return false;
        }
        math_dispatch.harmonic_kernel(values, weights, summed_weights, difficulty, weight_sum);
        return true;
    }

    void write_math_profile(std::FILE* file) {
        const fosu_dispatch::CpuFeatures& f = math_dispatch.features;
#ifdef PPPP_LOGISTIC_BINARY64
        std::fprintf(file, "Math compiler baseline: SSE2 or newer\n");
#elif defined(_M_IX86) || defined(__i386__)
        std::fprintf(file, "Math compiler baseline: x87\n");
#else
        std::fprintf(file, "Math compiler baseline: scalar\n");
#endif
        std::fprintf(file, "Math kernel: %s (requested: %s)\n", math_dispatch.name,
                     math_dispatch.requested);
        std::fprintf(file, "Logistic prefix reuse: %s\n", math_dispatch.reuse ? "enabled" : "disabled");
        std::fprintf(file, "Harmonic kernel: %s (requested: %s)\n", math_dispatch.harmonic_name,
                     math_dispatch.harmonic_requested);
        std::fprintf(file, "CPU features (SSE hardware, AVX OS-enabled):%s%s%s%s%s%s%s%s%s%s%s%s\n",
                     fosu_dispatch::cpu_has_mmx(f) ? " MMX" : "",
                     fosu_dispatch::cpu_has_sse(f) ? " SSE" : "",
                     fosu_dispatch::cpu_has_sse2(f) ? " SSE2" : "",
                     fosu_dispatch::cpu_has_sse3(f) ? " SSE3" : "",
                     fosu_dispatch::cpu_has_ssse3(f) ? " SSSE3" : "",
                     fosu_dispatch::cpu_has_sse41(f) ? " SSE4.1" : "",
                     fosu_dispatch::cpu_has_sse42(f) ? " SSE4.2" : "",
                     fosu_dispatch::supports_avx(f) ? " AVX" : "",
                     fosu_dispatch::supports_avx2_instructions(f) ? " AVX2" : "",
                     fosu_dispatch::supports_fma(f) ? " FMA3" : "",
                     fosu_dispatch::supports_avx512f(f) ? " AVX512F" : "",
                     fosu_dispatch::host_supports_neon() ? " NEON" : "");
#if defined(PPPP_MATH_SSE2)
        std::fprintf(file, "SSE2 math kernel eligibility: %s\n",
                     math_dispatch.sse2_supported ? "supported" : "unsupported");
#else
        std::fprintf(file, "SSE2 math kernel eligibility: not built\n");
#endif
#if defined(PPPP_MATH_AVX)
        std::fprintf(file, "AVX math kernel eligibility: %s\n",
                     math_dispatch.sse2_supported && fosu_dispatch::supports_avx(f) ? "supported" : "unsupported");
#else
        std::fprintf(file, "AVX math kernel eligibility: not built\n");
#endif
#if defined(PPPP_MATH_AVX512)
        std::fprintf(file, "AVX-512 math kernel eligibility: %s\n",
                     fosu_dispatch::supports_avx512_kernel(f) ? "supported" : "unsupported");
#else
        std::fprintf(file, "AVX-512 math kernel eligibility: not built\n");
#endif
    }
}} // namespace pppp::utils

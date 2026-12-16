// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include <cmath>
#include <vector>

#if defined(PPPP_ENGINE_SSE2) || defined(PPPP_ENGINE_SSSE3)
#include <emmintrin.h>
#elif defined(PPPP_ENGINE_AVX) || defined(PPPP_ENGINE_AVX512)
#include <immintrin.h>
#elif defined(PPPP_ENGINE_NEON)
#if defined(_MSC_VER)
#include <arm64_neon.h>
#else
#include <arm_neon.h>
#endif
#elif defined(PPPP_ENGINE_SCALAR)
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"
#endif

namespace pppp { namespace isa { namespace math { namespace PPPP_ENGINE_NS {
#if defined(PPPP_ENGINE_SCALAR)
    double logistic_sum(const std::vector<double>& values, double normalization, double midpoint,
                        double multiplier, double max_value, size_t i, double sum, double* prefix_sum) {
#ifdef PPPP_LOGISTIC_BINARY64
        for (; i < values.size(); i++) {
            sum += max_value / (1.0 + std::exp(multiplier * (midpoint - values[i] / normalization)));
        }
        if (prefix_sum) *prefix_sum = sum;
        return sum;
#else
        (void)i;
        (void)sum;
        (void)prefix_sum;
        return utils::from(values).sum(
            utils::bind(&utils::logistic, utils::_1 / normalization, midpoint, multiplier, max_value));
#endif
    }

    void harmonic_sum(const std::vector<double>& values, const std::vector<double>& weights,
                      size_t summed_weights, double& difficulty, double& weight_sum) {
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        // The sum of weights depends only on the number of ranks, not their values.
        for (size_t i = summed_weights; i < values.size(); i++) weight_sum += weights[i];
        for (size_t i = 0; i < values.size(); i++) difficulty += values[i] * weights[i];
#else
        (void)summed_weights;
        // Preserve the original x87 accumulation, including its intermediate precision.
        weight_sum = 0.0;
        for (size_t i = 0; i < values.size(); i++) {
            double weight = weights[i];
            weight_sum += weight;
            difficulty += values[i] * weight;
        }
#endif
    }
#elif defined(PPPP_ENGINE_SSE2) || defined(PPPP_ENGINE_SSSE3)
    double logistic_sum(const std::vector<double>& values, double normalization, double midpoint,
                        double multiplier, double max_value, size_t i, double sum, double* prefix_sum) {
        const __m128d norm = _mm_set1_pd(normalization);
        const __m128d mid = _mm_set1_pd(midpoint);
        const __m128d scale = _mm_set1_pd(multiplier);
        const __m128d maximum = _mm_set1_pd(max_value);
        const __m128d one = _mm_set1_pd(1.0);
        double lanes[32];
        const size_t size = values.size();
        const double* data = size ? &values[0] : 0;
        // Keep the common batch size constant so the compiler can unroll its loops.
        for (; size - i >= 32; i += 32) {
            for (size_t j = 0; j < 32; j += 2) {
                const __m128d x = _mm_div_pd(_mm_loadu_pd(data + i + j), norm);
                _mm_storeu_pd(lanes + j, _mm_mul_pd(scale, _mm_sub_pd(mid, x)));
            }
            for (size_t j = 0; j < 32; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < 32; j += 2) {
                const __m128d result = _mm_div_pd(maximum, _mm_add_pd(one, _mm_loadu_pd(lanes + j)));
                _mm_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < 32; j++) sum += lanes[j];
        }
        const size_t count = (size - i) / 2 * 2;
        if (count) {
            for (size_t j = 0; j < count; j += 2) {
                const __m128d x = _mm_div_pd(_mm_loadu_pd(data + i + j), norm);
                _mm_storeu_pd(lanes + j, _mm_mul_pd(scale, _mm_sub_pd(mid, x)));
            }
            for (size_t j = 0; j < count; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < count; j += 2) {
                const __m128d result = _mm_div_pd(maximum, _mm_add_pd(one, _mm_loadu_pd(lanes + j)));
                _mm_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < count; j++) sum += lanes[j];
            i += count;
        }
        if (prefix_sum) *prefix_sum = sum;
        for (; i < size; i++) {
            sum += max_value / (1.0 + std::exp(multiplier * (midpoint - data[i] / normalization)));
        }
        return sum;
    }

    void harmonic_sum(const std::vector<double>& values, const std::vector<double>& weights,
                      size_t summed_weights, double& difficulty, double& weight_sum) {
        __m128d sum = _mm_setzero_pd();
        size_t i = 0;
        for (; values.size() - i >= 2; i += 2) {
            const __m128d weighted = _mm_mul_pd(_mm_loadu_pd(&values[i]), _mm_loadu_pd(&weights[i]));
            sum = _mm_add_sd(sum, weighted);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(weighted, weighted));
        }
        // Multiply in parallel, but accumulate each rounded product in rank order.
        for (; i < values.size(); i++)
            sum = _mm_add_sd(sum, _mm_mul_sd(_mm_load_sd(&values[i]), _mm_load_sd(&weights[i])));
        _mm_store_sd(&difficulty, sum);
        __m128d weight = _mm_load_sd(&weight_sum);
        for (size_t j = summed_weights; j < values.size(); j++)
            weight = _mm_add_sd(weight, _mm_load_sd(&weights[j]));
        _mm_store_sd(&weight_sum, weight);
    }
#elif defined(PPPP_ENGINE_AVX)
    double logistic_sum(const std::vector<double>& values, double normalization, double midpoint,
                        double multiplier, double max_value, size_t i, double sum, double* prefix_sum) {
        const __m256d norm = _mm256_set1_pd(normalization);
        const __m256d mid = _mm256_set1_pd(midpoint);
        const __m256d scale = _mm256_set1_pd(multiplier);
        const __m256d maximum = _mm256_set1_pd(max_value);
        const __m256d one = _mm256_set1_pd(1.0);
        // Batch scalar exp calls to avoid a vector-state transition for each group of four.
        double lanes[32];
        const size_t size = values.size();
        const double* data = size ? &values[0] : 0;
        // Keep the common batch size constant so the compiler can unroll its loops.
        for (; size - i >= 32; i += 32) {
            for (size_t j = 0; j < 32; j += 4) {
                const __m256d x = _mm256_div_pd(_mm256_loadu_pd(data + i + j), norm);
                _mm256_storeu_pd(lanes + j, _mm256_mul_pd(scale, _mm256_sub_pd(mid, x)));
            }
            _mm256_zeroupper();
            for (size_t j = 0; j < 32; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < 32; j += 4) {
                const __m256d result = _mm256_div_pd(maximum, _mm256_add_pd(one, _mm256_loadu_pd(lanes + j)));
                _mm256_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < 32; j++) sum += lanes[j];
        }
        const size_t count = (size - i) / 4 * 4;
        if (count) {
            for (size_t j = 0; j < count; j += 4) {
                const __m256d x = _mm256_div_pd(_mm256_loadu_pd(data + i + j), norm);
                _mm256_storeu_pd(lanes + j, _mm256_mul_pd(scale, _mm256_sub_pd(mid, x)));
            }
            _mm256_zeroupper();
            for (size_t j = 0; j < count; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < count; j += 4) {
                const __m256d result = _mm256_div_pd(maximum, _mm256_add_pd(one, _mm256_loadu_pd(lanes + j)));
                _mm256_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < count; j++) sum += lanes[j];
            i += count;
        }
        _mm256_zeroupper();
        if (prefix_sum) *prefix_sum = sum;
        for (; i < size; i++) {
            sum += max_value / (1.0 + std::exp(multiplier * (midpoint - data[i] / normalization)));
        }
        return sum;
    }

    void harmonic_sum(const std::vector<double>& values, const std::vector<double>& weights,
                      size_t summed_weights, double& difficulty, double& weight_sum) {
        if (summed_weights == 0) {
            // Accumulate independent totals in separate lanes without changing rank order.
            __m128d sums = _mm_set_pd(weight_sum, 0.0);
            size_t i = 0;
            for (; values.size() - i >= 4; i += 4) {
                const __m256d w = _mm256_loadu_pd(&weights[i]);
                const __m256d weighted = _mm256_mul_pd(_mm256_loadu_pd(&values[i]), w);
                const __m256d lo = _mm256_unpacklo_pd(weighted, w);
                const __m256d hi = _mm256_unpackhi_pd(weighted, w);
                sums = _mm_add_pd(sums, _mm256_castpd256_pd128(lo));
                sums = _mm_add_pd(sums, _mm256_castpd256_pd128(hi));
                sums = _mm_add_pd(sums, _mm256_extractf128_pd(lo, 1));
                sums = _mm_add_pd(sums, _mm256_extractf128_pd(hi, 1));
            }
            for (; i < values.size(); i++) {
                const __m128d w = _mm_load_sd(&weights[i]);
                const __m128d weighted = _mm_mul_sd(_mm_load_sd(&values[i]), w);
                sums = _mm_add_pd(sums, _mm_unpacklo_pd(weighted, w));
            }
            _mm_store_sd(&difficulty, sums);
            _mm_storeh_pd(&weight_sum, sums);
            _mm256_zeroupper();
            return;
        }
        __m128d sum = _mm_setzero_pd();
        size_t i = 0;
        for (; values.size() - i >= 4; i += 4) {
            const __m256d weighted = _mm256_mul_pd(_mm256_loadu_pd(&values[i]), _mm256_loadu_pd(&weights[i]));
            const __m128d lo = _mm256_castpd256_pd128(weighted);
            const __m128d hi = _mm256_extractf128_pd(weighted, 1);
            sum = _mm_add_sd(sum, lo);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(lo, lo));
            sum = _mm_add_sd(sum, hi);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(hi, hi));
        }
        // Multiply in parallel, but accumulate each rounded product in rank order.
        for (; i < values.size(); i++)
            sum = _mm_add_sd(sum, _mm_mul_sd(_mm_load_sd(&values[i]), _mm_load_sd(&weights[i])));
        _mm_store_sd(&difficulty, sum);
        __m128d weight = _mm_load_sd(&weight_sum);
        for (size_t j = summed_weights; j < values.size(); j++)
            weight = _mm_add_sd(weight, _mm_load_sd(&weights[j]));
        _mm_store_sd(&weight_sum, weight);
        _mm256_zeroupper();
    }
#elif defined(PPPP_ENGINE_AVX512)
    double logistic_sum(const std::vector<double>& values, double normalization, double midpoint,
                        double multiplier, double max_value, size_t i, double sum, double* prefix_sum) {
        const __m512d norm = _mm512_set1_pd(normalization);
        const __m512d mid = _mm512_set1_pd(midpoint);
        const __m512d scale = _mm512_set1_pd(multiplier);
        const __m512d maximum = _mm512_set1_pd(max_value);
        const __m512d one = _mm512_set1_pd(1.0);
        // Batch scalar exp calls to avoid a vector-state transition for each group of eight.
        double lanes[32];
        const size_t size = values.size();
        const double* data = size ? &values[0] : 0;
        // Keep the common batch size constant so the compiler can unroll its loops.
        for (; size - i >= 32; i += 32) {
            for (size_t j = 0; j < 32; j += 8) {
                const __m512d x = _mm512_div_pd(_mm512_loadu_pd(data + i + j), norm);
                _mm512_storeu_pd(lanes + j, _mm512_mul_pd(scale, _mm512_sub_pd(mid, x)));
            }
            _mm256_zeroupper();
            for (size_t j = 0; j < 32; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < 32; j += 8) {
                const __m512d result = _mm512_div_pd(maximum, _mm512_add_pd(one, _mm512_loadu_pd(lanes + j)));
                _mm512_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < 32; j += 8) {
                sum += lanes[j + 0];
                sum += lanes[j + 1];
                sum += lanes[j + 2];
                sum += lanes[j + 3];
                sum += lanes[j + 4];
                sum += lanes[j + 5];
                sum += lanes[j + 6];
                sum += lanes[j + 7];
            }
        }
        const size_t count = (size - i) / 8 * 8;
        if (count) {
            for (size_t j = 0; j < count; j += 8) {
                const __m512d x = _mm512_div_pd(_mm512_loadu_pd(data + i + j), norm);
                _mm512_storeu_pd(lanes + j, _mm512_mul_pd(scale, _mm512_sub_pd(mid, x)));
            }
            _mm256_zeroupper();
            for (size_t j = 0; j < count; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < count; j += 8) {
                const __m512d result = _mm512_div_pd(maximum, _mm512_add_pd(one, _mm512_loadu_pd(lanes + j)));
                _mm512_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < count; j += 8) {
                sum += lanes[j + 0];
                sum += lanes[j + 1];
                sum += lanes[j + 2];
                sum += lanes[j + 3];
                sum += lanes[j + 4];
                sum += lanes[j + 5];
                sum += lanes[j + 6];
                sum += lanes[j + 7];
            }
            i += count;
        }
        _mm256_zeroupper();
        if (prefix_sum) *prefix_sum = sum;
        for (; i < size; i++) {
            sum += max_value / (1.0 + std::exp(multiplier * (midpoint - data[i] / normalization)));
        }
        return sum;
    }

    void harmonic_sum(const std::vector<double>& values, const std::vector<double>& weights,
                      size_t summed_weights, double& difficulty, double& weight_sum) {
        if (summed_weights == 0) {
            __m128d sums = _mm_set_pd(weight_sum, 0.0);
            size_t i = 0;
            for (; values.size() - i >= 8; i += 8) {
                const __m512d w = _mm512_loadu_pd(&weights[i]);
                const __m512d weighted = _mm512_mul_pd(_mm512_loadu_pd(&values[i]), w);
                const __m128d p0 = _mm512_castpd512_pd128(weighted);
                const __m128d p1 = _mm512_extractf64x2_pd(weighted, 1);
                const __m128d p2 = _mm512_extractf64x2_pd(weighted, 2);
                const __m128d p3 = _mm512_extractf64x2_pd(weighted, 3);
                const __m128d w0 = _mm512_castpd512_pd128(w);
                const __m128d w1 = _mm512_extractf64x2_pd(w, 1);
                const __m128d w2 = _mm512_extractf64x2_pd(w, 2);
                const __m128d w3 = _mm512_extractf64x2_pd(w, 3);
                sums = _mm_add_pd(sums, _mm_unpacklo_pd(p0, w0));
                sums = _mm_add_pd(sums, _mm_unpackhi_pd(p0, w0));
                sums = _mm_add_pd(sums, _mm_unpacklo_pd(p1, w1));
                sums = _mm_add_pd(sums, _mm_unpackhi_pd(p1, w1));
                sums = _mm_add_pd(sums, _mm_unpacklo_pd(p2, w2));
                sums = _mm_add_pd(sums, _mm_unpackhi_pd(p2, w2));
                sums = _mm_add_pd(sums, _mm_unpacklo_pd(p3, w3));
                sums = _mm_add_pd(sums, _mm_unpackhi_pd(p3, w3));
            }
            for (; i < values.size(); i++) {
                const __m128d w = _mm_load_sd(&weights[i]);
                const __m128d weighted = _mm_mul_sd(_mm_load_sd(&values[i]), w);
                sums = _mm_add_pd(sums, _mm_unpacklo_pd(weighted, w));
            }
            _mm_store_sd(&difficulty, sums);
            _mm_storeh_pd(&weight_sum, sums);
            _mm256_zeroupper();
            return;
        }

        __m128d sum = _mm_setzero_pd();
        size_t i = 0;
        for (; values.size() - i >= 8; i += 8) {
            const __m512d weighted = _mm512_mul_pd(_mm512_loadu_pd(&values[i]), _mm512_loadu_pd(&weights[i]));
            const __m128d p0 = _mm512_castpd512_pd128(weighted);
            const __m128d p1 = _mm512_extractf64x2_pd(weighted, 1);
            const __m128d p2 = _mm512_extractf64x2_pd(weighted, 2);
            const __m128d p3 = _mm512_extractf64x2_pd(weighted, 3);
            sum = _mm_add_sd(sum, p0);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(p0, p0));
            sum = _mm_add_sd(sum, p1);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(p1, p1));
            sum = _mm_add_sd(sum, p2);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(p2, p2));
            sum = _mm_add_sd(sum, p3);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(p3, p3));
        }
        for (; i < values.size(); i++)
            sum = _mm_add_sd(sum, _mm_mul_sd(_mm_load_sd(&values[i]), _mm_load_sd(&weights[i])));
        _mm_store_sd(&difficulty, sum);
        __m128d weight = _mm_load_sd(&weight_sum);
        for (size_t j = summed_weights; j < values.size(); j++)
            weight = _mm_add_sd(weight, _mm_load_sd(&weights[j]));
        _mm_store_sd(&weight_sum, weight);
        _mm256_zeroupper();
    }
#elif defined(PPPP_ENGINE_NEON)
    double logistic_sum(const std::vector<double>& values, double normalization, double midpoint,
                        double multiplier, double max_value, size_t i, double sum, double* prefix_sum) {
        const float64x2_t norm = vdupq_n_f64(normalization);
        const float64x2_t mid = vdupq_n_f64(midpoint);
        const float64x2_t scale = vdupq_n_f64(multiplier);
        const float64x2_t maximum = vdupq_n_f64(max_value);
        const float64x2_t one = vdupq_n_f64(1.0);
        double lanes[32];
        const size_t size = values.size();
        const double* data = size ? &values[0] : 0;
        // Keep the common batch size constant so the compiler can unroll its loops.
        for (; size - i >= 32; i += 32) {
            for (size_t j = 0; j < 32; j += 2) {
                const float64x2_t x = vdivq_f64(vld1q_f64(data + i + j), norm);
                vst1q_f64(lanes + j, vmulq_f64(scale, vsubq_f64(mid, x)));
            }
            for (size_t j = 0; j < 32; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < 32; j += 2) {
                const float64x2_t result = vdivq_f64(maximum, vaddq_f64(one, vld1q_f64(lanes + j)));
                vst1q_f64(lanes + j, result);
            }
            for (size_t j = 0; j < 32; j++) sum += lanes[j];
        }
        const size_t count = (size - i) / 2 * 2;
        if (count) {
            for (size_t j = 0; j < count; j += 2) {
                const float64x2_t x = vdivq_f64(vld1q_f64(data + i + j), norm);
                vst1q_f64(lanes + j, vmulq_f64(scale, vsubq_f64(mid, x)));
            }
            for (size_t j = 0; j < count; j++) lanes[j] = std::exp(lanes[j]);
            for (size_t j = 0; j < count; j += 2) {
                const float64x2_t result = vdivq_f64(maximum, vaddq_f64(one, vld1q_f64(lanes + j)));
                vst1q_f64(lanes + j, result);
            }
            for (size_t j = 0; j < count; j++) sum += lanes[j];
            i += count;
        }
        if (prefix_sum) *prefix_sum = sum;
        for (; i < size; i++) {
            sum += max_value / (1.0 + std::exp(multiplier * (midpoint - data[i] / normalization)));
        }
        return sum;
    }

    void harmonic_sum(const std::vector<double>& values, const std::vector<double>& weights,
                      size_t summed_weights, double& difficulty, double& weight_sum) {
        double sum = 0.0;
        size_t i = 0;
        for (; values.size() - i >= 2; i += 2) {
            const float64x2_t weighted = vmulq_f64(vld1q_f64(&values[i]), vld1q_f64(&weights[i]));
            sum += vgetq_lane_f64(weighted, 0);
            sum += vgetq_lane_f64(weighted, 1);
        }
        // Multiply in parallel, but accumulate each rounded product in rank order.
        for (; i < values.size(); i++) sum += values[i] * weights[i];
        difficulty = sum;
        double weight = weight_sum;
        for (size_t j = summed_weights; j < values.size(); j++) weight += weights[j];
        weight_sum = weight;
    }
#endif
}}}} // namespace pppp::isa::math::PPPP_ENGINE_NS

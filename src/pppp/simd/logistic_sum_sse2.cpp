// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/utils/logistic_sum.h"
#include "pppp/utils/difficulty_calculation_utils.h"
#include <cmath>
#include <emmintrin.h>

namespace pppp { namespace utils {
    double logistic_sum_sse2(const std::vector<double>& values, double normalization, double midpoint,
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
            for (size_t j = 0; j < 32; j++) {
                lanes[j] = std::exp(lanes[j]);
            }
            for (size_t j = 0; j < 32; j += 2) {
                const __m128d result = _mm_div_pd(maximum, _mm_add_pd(one, _mm_loadu_pd(lanes + j)));
                _mm_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < 32; j++) {
                sum += lanes[j];
            }
        }
        const size_t count = (size - i) / 2 * 2;
        if (count) {
            for (size_t j = 0; j < count; j += 2) {
                const __m128d x = _mm_div_pd(_mm_loadu_pd(data + i + j), norm);
                _mm_storeu_pd(lanes + j, _mm_mul_pd(scale, _mm_sub_pd(mid, x)));
            }
            for (size_t j = 0; j < count; j++) {
                lanes[j] = std::exp(lanes[j]);
            }
            for (size_t j = 0; j < count; j += 2) {
                const __m128d result = _mm_div_pd(maximum, _mm_add_pd(one, _mm_loadu_pd(lanes + j)));
                _mm_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < count; j++) {
                sum += lanes[j];
            }
            i += count;
        }
        if (prefix_sum) {
            *prefix_sum = sum;
        }
        for (; i < size; i++) {
            sum += logistic(data[i] / normalization, midpoint, multiplier, max_value);
        }
        return sum;
    }
}} // namespace pppp::utils

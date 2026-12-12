// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/utils/difficulty_calculation_utils.h"
#include "pppp/utils/logistic_sum.h"
#include <cmath>
#include <immintrin.h>

namespace pppp { namespace utils {
    double logistic_sum_avx(const std::vector<double>& values, double normalization, double midpoint,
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
            for (size_t j = 0; j < 32; j++) {
                lanes[j] = std::exp(lanes[j]);
            }
            for (size_t j = 0; j < 32; j += 4) {
                const __m256d result = _mm256_div_pd(maximum, _mm256_add_pd(one, _mm256_loadu_pd(lanes + j)));
                _mm256_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < 32; j++) {
                sum += lanes[j];
            }
        }
        const size_t count = (size - i) / 4 * 4;
        if (count) {
            for (size_t j = 0; j < count; j += 4) {
                const __m256d x = _mm256_div_pd(_mm256_loadu_pd(data + i + j), norm);
                _mm256_storeu_pd(lanes + j, _mm256_mul_pd(scale, _mm256_sub_pd(mid, x)));
            }
            _mm256_zeroupper();
            for (size_t j = 0; j < count; j++) {
                lanes[j] = std::exp(lanes[j]);
            }
            for (size_t j = 0; j < count; j += 4) {
                const __m256d result = _mm256_div_pd(maximum, _mm256_add_pd(one, _mm256_loadu_pd(lanes + j)));
                _mm256_storeu_pd(lanes + j, result);
            }
            for (size_t j = 0; j < count; j++) {
                sum += lanes[j];
            }
            i += count;
        }
        _mm256_zeroupper();
        if (prefix_sum) {
            *prefix_sum = sum;
        }
        for (; i < size; i++) {
            sum += logistic(data[i] / normalization, midpoint, multiplier, max_value);
        }
        return sum;
    }
}} // namespace pppp::utils

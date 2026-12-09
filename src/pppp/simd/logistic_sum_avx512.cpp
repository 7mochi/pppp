// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/utils/difficulty_calculation_utils.h"
#include "pppp/utils/logistic_sum.h"
#include <cmath>
#include <immintrin.h>

namespace pppp { namespace utils {
    double logistic_sum_avx512(const std::vector<double>& values, double normalization, double midpoint,
                               double multiplier, double max_value, size_t i, double sum,
                               double* prefix_sum) {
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
            for (size_t j = 0; j < 32; j++) {
                lanes[j] = std::exp(lanes[j]);
            }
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
            for (size_t j = 0; j < count; j++) {
                lanes[j] = std::exp(lanes[j]);
            }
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
        if (prefix_sum) {
            *prefix_sum = sum;
        }
        for (; i < size; i++) {
            sum += logistic(data[i] / normalization, midpoint, multiplier, max_value);
        }
        return sum;
    }
}} // namespace pppp::utils

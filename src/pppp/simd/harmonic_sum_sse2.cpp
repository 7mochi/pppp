// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/utils/harmonic_sum.h"
#include <emmintrin.h>

namespace pppp { namespace utils {
    void harmonic_sum_sse2(const std::vector<double>& values, const std::vector<double>& weights,
                           size_t summed_weights, double& difficulty, double& weight_sum) {
        __m128d sum = _mm_setzero_pd();
        size_t i = 0;
        for (; values.size() - i >= 2; i += 2) {
            const __m128d weighted = _mm_mul_pd(_mm_loadu_pd(&values[i]), _mm_loadu_pd(&weights[i]));
            sum = _mm_add_sd(sum, weighted);
            sum = _mm_add_sd(sum, _mm_unpackhi_pd(weighted, weighted));
        }
        // Multiply in parallel, but accumulate each rounded product in rank order.
        for (; i < values.size(); i++) {
            sum = _mm_add_sd(sum, _mm_mul_sd(_mm_load_sd(&values[i]), _mm_load_sd(&weights[i])));
        }
        _mm_store_sd(&difficulty, sum);
        __m128d weight = _mm_load_sd(&weight_sum);
        for (size_t j = summed_weights; j < values.size(); j++) {
            weight = _mm_add_sd(weight, _mm_load_sd(&weights[j]));
        }
        _mm_store_sd(&weight_sum, weight);
    }
}} // namespace pppp::utils

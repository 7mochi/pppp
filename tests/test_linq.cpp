// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/utils/difficulty_calculation_utils.h"
#include "pppp/utils/harmonic_sum.h"
#include "pppp/utils/linq/csharp.h"
#include "pppp/utils/logistic_sum.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <doctest.h>
#include <vector>

namespace linq = ::pppp::utils::linq;

TEST_CASE("to_list is repeatable and does not outlive its own storage") {
    std::vector<double> source;
    source.push_back(1.0);
    source.push_back(2.0);
    source.push_back(3.0);

    linq::Enumerable<double> sequence = linq::from(source).where(linq::_1 > 0.0);

    {
        const std::vector<double> first = sequence.to_list();
        CHECK(first.size() == 3u);
    }

    const std::vector<double> second = sequence.to_list();
    CHECK(second.size() == 3u);
    CHECK(second[0] == 1.0);
    CHECK(second[2] == 3.0);
}

TEST_CASE("a copied owned sequence is independent of its source") {
    std::vector<double> source;
    source.push_back(2.0);
    source.push_back(1.0);
    source.push_back(3.0);

    linq::Enumerable<double> original = linq::from(source).where(linq::_1 > 0.0);
    linq::Enumerable<double> copy = original;

    CHECK(copy.to_list() == original.to_list());

    // Consuming the copy must leave the original untouched.
    copy.take(1).to_list();
    CHECK(original.to_list().size() == 3u);
}

TEST_CASE("logistic sum preserves scalar order for odd and even lengths") {
    std::vector<double> values;
    const double midpoints[] = {0.88, 1.15};
    const double multipliers[] = {10.0, 5.0};
    const double normalizations[] = {0.001, 1.0, 100.0};
    for (size_t n = 0; n < 128; n++) {
        for (size_t j = 0; j < 2; j++) {
            for (size_t k = 0; k < 3; k++) {
                const double expected = linq::from(values).sum(linq::bind(
                    &pppp::utils::logistic, linq::_1 / normalizations[k], midpoints[j], multipliers[j], 1.1));
                const double actual =
                    pppp::utils::logistic_sum(values, normalizations[k], midpoints[j], multipliers[j], 1.1);
#if (defined(__i386__) && !defined(__SSE2__)) ||                                                             \
    (defined(_M_IX86) && (!defined(_M_IX86_FP) || _M_IX86_FP < 2))
                // x87 intermediate precision can differ from the packed binary64 kernel.
                const char* isa = std::getenv("PPPP_MATH_ISA");
                if (isa && std::strcmp(isa, "scalar") == 0) {
                    CHECK(actual == expected);
                } else {
                    CHECK(std::fabs(actual - expected) <= 1e-12 * (1.0 + std::fabs(expected)));
                }
#else
                CHECK(actual == expected);
#endif
            }
        }
        values.push_back(static_cast<double>((n * 37) % 101) / 10.0);
    }
}

TEST_CASE("harmonic SIMD sum preserves rank order and extends the weight prefix") {
    std::vector<double> values;
    std::vector<double> weights;
    double weight_sum = 0.0;
    size_t summed_weights = 0;
    for (size_t n = 0; n < 257; n++) {
        double actual = 0.0;
        if (!pppp::utils::try_harmonic_sum(values, weights, summed_weights, actual, weight_sum)) {
            return; // The scalar path is exercised by difficulty regression tests.
        }
        volatile double expected = 0.0;
        volatile double expected_weights = 0.0;
        for (size_t i = 0; i < values.size(); i++) {
            volatile double product = values[i] * weights[i];
            expected += product;
            expected_weights += weights[i];
        }
#if (defined(__i386__) && !defined(__SSE2__)) ||                                                             \
    (defined(_M_IX86) && (!defined(_M_IX86_FP) || _M_IX86_FP < 2))
        CHECK(std::fabs(actual - expected) <= 1e-12 * (1.0 + std::fabs(expected)));
        CHECK(std::fabs(weight_sum - expected_weights) <= 1e-12 * (1.0 + std::fabs(expected_weights)));
#else
        CHECK(actual == expected);
        CHECK(weight_sum == expected_weights);
#endif
        summed_weights = values.size();
        values.insert(values.begin() + values.size() / 2, static_cast<double>((n * 37) % 101) / 10.0);
        weights.push_back(1.0 / (1.0 + static_cast<double>(n)));
    }
    // A shorter transformed prefix must start the sum again from zero.
    values.resize(17);
    weight_sum = 0.0;
    double actual = 0.0;
    REQUIRE(pppp::utils::try_harmonic_sum(values, weights, 0, actual, weight_sum));
    volatile double expected = 0.0;
    volatile double expected_weights = 0.0;
    for (size_t i = 0; i < values.size(); i++) {
        volatile double product = values[i] * weights[i];
        expected += product;
        expected_weights += weights[i];
    }
#if (defined(__i386__) && !defined(__SSE2__)) ||                                                             \
    (defined(_M_IX86) && (!defined(_M_IX86_FP) || _M_IX86_FP < 2))
    CHECK(std::fabs(actual - expected) <= 1e-12 * (1.0 + std::fabs(expected)));
    CHECK(std::fabs(weight_sum - expected_weights) <= 1e-12 * (1.0 + std::fabs(expected_weights)));
#else
    CHECK(actual == expected);
    CHECK(weight_sum == expected_weights);
#endif
}

TEST_CASE("incremental logistic sum reuses only a compatible append-only prefix") {
    std::vector<double> values;
    pppp::utils::IncrementalLogisticSum sum;
    for (size_t n = 0; n < 257; n++) {
        double norm = n / 17 + 1.0;
        double mid = n < 140 ? 0.88 : 1.15;
        double scale = n < 140 ? 10.0 : 5.0;
        double maximum = n < 200 ? 1.1 : 0.9;
        double expected = pppp::utils::logistic_sum(values, norm, mid, scale, maximum);
        CHECK(sum.calculate(values, norm, mid, scale, maximum) == expected);
        CHECK(sum.calculate(values, norm, mid, scale, maximum) == expected);
        values.push_back(static_cast<double>((n * 37) % 101) / 10.0);
    }
    values.resize(5);
    CHECK(sum.calculate(values, 16.0, 1.15, 5.0, 0.9) ==
          pppp::utils::logistic_sum(values, 16.0, 1.15, 5.0, 0.9));
}

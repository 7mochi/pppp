#include "pppp/isa/math/engine.h"
#include "pppp/rulesets/shared/difficulty/incremental_logistic_sum.h"
#include "pppp/rulesets/shared/difficulty/weighted_strain_sum.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#if (defined(__i386__) && !defined(__SSE2__)) ||                                                             \
    (defined(_M_IX86) && (!defined(_M_IX86_FP) || _M_IX86_FP < 2))
#include <cmath>
#endif

#include <cstdlib>
#include <cstring>
#include <doctest.h>
#include <ostream> // IWYU pragma: keep
#include <vector>

namespace pppp { namespace test {
    TEST_CASE("the logistic kernel matches the scalar sum") {
        std::vector<double> values;
        const double midpoints[] = {0.88, 1.15};
        const double multipliers[] = {10.0, 5.0};
        const double normalizations[] = {0.001, 1.0, 100.0};
        for (size_t n = 0; n < 128; n++) {
            for (size_t j = 0; j < 2; j++) {
                for (size_t k = 0; k < 3; k++) {
                    const double expected = pppp::utils::from(values).sum(
                        pppp::utils::bind(&pppp::utils::logistic, pppp::utils::_1 / normalizations[k],
                                          midpoints[j], multipliers[j], 1.1));
                    const double actual = pppp::isa::math::get_active_implementation()->logistic(
                        values, normalizations[k], midpoints[j], multipliers[j], 1.1, 0, 0.0, 0);
#if (defined(__i386__) && !defined(__SSE2__)) ||                                                             \
    (defined(_M_IX86) && (!defined(_M_IX86_FP) || _M_IX86_FP < 2))
                    const char* isa = std::getenv("PPPP_MATH_ISA");
                    if (isa && std::strcmp(isa, "scalar") == 0) CHECK(actual == expected);
                    else CHECK(std::fabs(actual - expected) <= 1e-12 * (1.0 + std::fabs(expected)));
#else
                    CHECK(actual == expected);
#endif
                }
            }
            values.push_back(static_cast<double>((n * 37) % 101) / 10.0);
        }
    }

    TEST_CASE("the harmonic kernel matches a sequential weighted sum") {
        std::vector<double> values;
        std::vector<double> weights;
        double weight_sum = 0.0;
        size_t summed_weights = 0;
        const pppp::isa::math::Implementation& impl = *pppp::isa::math::get_active_harmonic_implementation();
        for (size_t n = 0; n < 257; n++) {
            double actual = 0.0;
            impl.harmonic(values, weights, summed_weights, actual, weight_sum);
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
        values.resize(17);
        weight_sum = 0.0;
        double actual = 0.0;
        impl.harmonic(values, weights, 0, actual, weight_sum);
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

    TEST_CASE("the incremental logistic sum reuses a compatible prefix") {
        const bool previous_reuse = pppp::isa::math::reuse_enabled();
        pppp::isa::math::set_reuse_for_tests(true);
        std::vector<double> values;
        pppp::shared::IncrementalLogisticSum sum;
        for (size_t n = 0; n < 257; n++) {
            double norm = n / 17 + 1.0;
            double mid = n < 140 ? 0.88 : 1.15;
            double scale = n < 140 ? 10.0 : 5.0;
            double maximum = n < 200 ? 1.1 : 0.9;
            double expected = pppp::isa::math::get_active_implementation()->logistic(values, norm, mid, scale,
                                                                                     maximum, 0, 0.0, 0);
            CHECK(sum.calculate(values, norm, mid, scale, maximum) == expected);
            CHECK(sum.calculate(values, norm, mid, scale, maximum) == expected);
            values.push_back(static_cast<double>((n * 37) % 101) / 10.0);
        }
        values.resize(5);
        CHECK(
            sum.calculate(values, 16.0, 1.15, 5.0, 0.9) ==
            pppp::isa::math::get_active_implementation()->logistic(values, 16.0, 1.15, 5.0, 0.9, 0, 0.0, 0));
        pppp::isa::math::set_reuse_for_tests(previous_reuse);
    }

    TEST_CASE("the weighted strain sum matches the scalar sum across appends and maximum changes") {
        std::vector<double> strains;
        pppp::shared::WeightedStrainSum sum;
        for (size_t n = 0; n < 129; n++) {
            const double maximum = n < 80 ? 10.0 : 7.0;
            double expected = 0.0;
            for (size_t i = 0; i < strains.size(); i++)
                expected += pppp::utils::logistic(strains[i] / maximum, 0.5, 12.0, 1.0);
            const double actual = sum.calculate(strains, maximum);
#if (defined(__i386__) && !defined(__SSE2__)) ||                                                             \
    (defined(_M_IX86) && (!defined(_M_IX86_FP) || _M_IX86_FP < 2))
            CHECK(std::fabs(actual - expected) <= 1e-12 * (1.0 + std::fabs(expected)));
#else
            CHECK(actual == expected);
#endif
            CHECK(sum.calculate(strains, maximum) == actual);
            strains.push_back(static_cast<double>((n * 37) % 101) / 10.0);
        }
    }
}} // namespace pppp::test

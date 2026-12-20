// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/precision.h"

#include <cmath>
#include <limits>

namespace pppp { namespace utils {
    inline double pow(double x, double exponent) { return std::pow(x, exponent); }

    inline double pow(double x, int exponent) {
        switch (exponent) {
            case 0: return 1.0;
            case 1: return x;
            case 2: return x * x;
            case 3: return x * x * x;
            case 4: return x * x * x * x;
            case 5: return x * x * x * x * x; // This is the largest value used in diffcalc right now.
            default: return std::pow(x, static_cast<double>(exponent));
        }
    }

    /// Converts BPM value into milliseconds
    /// @param bpm Beats per minute
    /// @param delimiter Which rhythm delimiter to use, default is 1/4
    /// @returns BPM converted to milliseconds
    inline double bpm_to_milliseconds(double bpm, int delimiter = 4) { return 60000.0 / delimiter / bpm; }

    /// Converts milliseconds value into a BPM value
    /// @param ms Milliseconds
    /// @param delimiter Which rhythm delimiter to use, default is 1/4
    /// @returns Milliseconds converted to beats per minute
    inline double milliseconds_to_bpm(double ms, int delimiter = 4) { return 60000.0 / (ms * delimiter); }

    /// Calculates a S-shaped logistic function (https://en.wikipedia.org/wiki/Logistic_function)
    /// @param x Value to calculate the function for
    /// @param midpoint How much the function midpoint is offset from zero `x`
    /// @param multiplier Growth rate of the function
    /// @param max_value Maximum value returnable by the function
    /// @returns The output of logistic function of `x`
    inline double logistic(double x, double midpoint, double multiplier, double max_value = 1.0) {
        return max_value / (1.0 + std::exp(multiplier * (midpoint - x)));
    }

    /// Calculates a S-shaped logistic function (https://en.wikipedia.org/wiki/Logistic_function)
    /// @param exponent Exponent
    /// @param max_value Maximum value returnable by the function
    /// @returns The output of logistic function
    inline double logistic(double exponent, double max_value = 1.0) {
        return max_value / (1.0 + std::exp(exponent));
    }

    /// Returns the <i>p</i>-norm of an <i>n</i>-dimensional vector
    /// (https://en.wikipedia.org/wiki/Norm_(mathematics))
    /// @param p The value of <i>p</i> to calculate the norm for.
    /// @param v1 A coefficient of the vector.
    /// @param v2 A coefficient of the vector.
    /// @returns The <i>p</i>-norm of the vector.
    inline double norm(double p, double v1, double v2) {
        double s = pow(v1, p) + pow(v2, p);
        return pow(s, 1.0 / p);
    }

    /// Returns the <i>p</i>-norm of an <i>n</i>-dimensional vector
    /// (https://en.wikipedia.org/wiki/Norm_(mathematics))
    /// @param p The value of <i>p</i> to calculate the norm for.
    /// @param v1 A coefficient of the vector.
    /// @param v2 A coefficient of the vector.
    /// @param v3 A coefficient of the vector.
    /// @returns The <i>p</i>-norm of the vector.
    inline double norm(double p, double v1, double v2, double v3) {
        double s = pow(v1, p) + pow(v2, p) + pow(v3, p);
        return pow(s, 1.0 / p);
    }

    /// Returns the <i>p</i>-norm of an <i>n</i>-dimensional vector
    /// (https://en.wikipedia.org/wiki/Norm_(mathematics))
    /// @param p The value of <i>p</i> to calculate the norm for.
    /// @param v1 A coefficient of the vector.
    /// @param v2 A coefficient of the vector.
    /// @param v3 A coefficient of the vector.
    /// @param v4 A coefficient of the vector.
    /// @returns The <i>p</i>-norm of the vector.
    inline double norm(double p, double v1, double v2, double v3, double v4) {
        double s = pow(v1, p) + pow(v2, p) + pow(v3, p) + pow(v4, p);
        return pow(s, 1.0 / p);
    }

    /// Calculates a Gaussian-based bell curve function (https://en.wikipedia.org/wiki/Gaussian_function).
    /// Note that this is *not* the normal distribution, which normalizes the height to 1/(width * sqrt(2pi)).
    /// @param x Value to calculate the function for
    /// @param mean The mean (center) of the bell curve
    /// @param width The width (spread) of the curve
    /// @param height Multiplier to adjust the curve's height
    /// @returns The output of the bell curve function of `x`
    inline double gaussian_curve(double x, double mean, double width, double height = 1.0) {
        return height * std::exp(-0.5 * (pow(x - mean, 2) / pow(width, 2)));
    }

    /// Smoothstep function (https://en.wikipedia.org/wiki/Smoothstep)
    /// @param x Value to calculate the function for
    /// @param start Value at which function returns 0
    /// @param end_val Value at which function returns 1
    inline double smoothstep(double x, double start, double end_val) {
        x = utils::clamp((x - start) / (end_val - start), 0.0, 1.0);
        return x * x * (3.0 - 2.0 * x);
    }

    /// Calculates a Smoothstep bell curve that returns 1 for x = mean, and smoothly reducing it's
    /// value to 0 over width
    /// @param x Value to calculate the function for
    /// @param mean Value of x, for which return value will be the highest (=1)
    /// @param width Range [mean - width, mean + width] where function will change values
    /// @returns The output of the smoothstep bell curve function of `x`
    inline double smoothstep_bell_curve(double x, double mean, double width) {
        x -= mean;
        x = x > 0.0 ? (width - x) : (width + x);
        return smoothstep(x, 0.0, width);
    }

    /// Calculates a Smoothstep bell curve that returns 1 for x = mean, and smoothly reducing it's value to 0
    /// over width
    inline double smoothstep_bell_curve(double x) {
        x = 0.5 - std::fabs(x - 0.5);
        x = utils::clamp(x * 2.0, 0.0, 1.0);
        return x * x * (3.0 - 2.0 * x);
    }

    /// Smootherstep function (https://en.wikipedia.org/wiki/Smoothstep#Variations)
    /// @param x Value to calculate the function for
    /// @param start Value at which function returns 0
    /// @param end_val Value at which function returns 1
    inline double smootherstep(double x, double start, double end_val) {
        x = utils::clamp((x - start) / (end_val - start), 0.0, 1.0);
        return x * x * x * (x * (6.0 * x - 15.0) + 10.0);
    }

    /// Reverse linear interpolation function (https://en.wikipedia.org/wiki/Linear_interpolation)
    /// @param x Value to calculate the function for
    /// @param start Value at which function returns 0
    /// @param end_val Value at which function returns 1
    inline double reverse_lerp(double x, double start, double end_val) {
        return utils::clamp((x - start) / (end_val - start), 0.0, 1.0);
    }

    /// Error function (https://en.wikipedia.org/wiki/Error_function)
    /// @param x Value to calculate the function for
    inline double erf(double x) {
        if (x == 0.0) return 0.0;
        if (x == std::numeric_limits<double>::infinity()) return 1.0;
        if (x == -std::numeric_limits<double>::infinity()) return -1.0;
        if (x != x) return x;

        // Constants for approximation (Abramowitz and Stegun formula 7.1.26)
        double t = 1.0 / (1.0 + 0.3275911 * std::fabs(x));
        double tau =
            t * (0.254829592 + t * (-0.284496736 + t * (1.421413741 + t * (-1.453152027 + t * 1.061405429))));
        double result = 1.0 - tau * std::exp(-x * x);
        return x >= 0.0 ? result : -result;
    }

    /// Finds the P(-z < X < +z) for a normal distribution X with a mean of zero and standard deviation sigma.
    inline double probability_normal(double z, double sigma) { return erf(z / (sigma * SQRT2)); }

    /// Inverse error function (https://en.wikipedia.org/wiki/Error_function)
    /// @param x Value to calculate the function for
    inline double erf_inv(double x) {
        if (x <= -1.0) return -std::numeric_limits<double>::infinity();
        if (x >= 1.0) return std::numeric_limits<double>::infinity();
        if (x == 0.0) return 0.0;

        const double a = 0.147;
        double sgn = (x > 0.0) ? 1.0 : -1.0;
        x = std::fabs(x);

        double ln = std::log(1 - x * x);
        double t1 = 2 / (PI_D * a) + ln / 2;
        double t2 = ln / a;
        double base_approx = std::sqrt(t1 * t1 - t2) - t1;

        // Correction reduces max error from -0.005 to -0.00045.
        double c = x >= 0.85 ? pow((x - 0.85) / 0.293, 8) : 0;
        return sgn * (std::sqrt(base_approx) + c);
    }
}} // namespace pppp::utils

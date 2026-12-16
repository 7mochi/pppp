// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/utils/vector2.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#endif

namespace pppp { namespace internal {
    struct CurvePoint {
        float x, y;

        CurvePoint operator+(CurvePoint b) const { return make(x + b.x, y + b.y); }
        CurvePoint operator-(CurvePoint b) const { return make(x - b.x, y - b.y); }
        CurvePoint operator*(float scale) const { return make(x * scale, y * scale); }
        CurvePoint operator/(float scale) const { return make(x / scale, y / scale); }
        float squared_length() const { return x * x + y * y; }
        float length() const { return std::sqrt(squared_length()); }

        static CurvePoint make(float px, float py) {
            CurvePoint p;
            p.x = px;
            p.y = py;
            return p;
        }

        static CurvePoint zero() { return make(0.0f, 0.0f); }
    };

    inline bool operator==(CurvePoint a, CurvePoint b) { return a.x == b.x && a.y == b.y; }
    inline bool operator!=(CurvePoint a, CurvePoint b) { return !(a == b); }

    struct CurveBuffers {
        std::vector<CurvePoint> relative;
        std::vector<CurvePoint> curve_points;
        std::vector<double> lengths;
        std::vector<CurvePoint> bezier_buffers;
        std::vector<CurvePoint> bspline_work;
        std::vector<CurvePoint> bspline_bezier;
    };

    struct CurveVertices {
        std::vector<CurvePoint>& points;
        std::vector<CurvePoint>& bezier_buffers;
        std::vector<CurvePoint>& bspline_work;
        std::vector<CurvePoint>& bspline_bezier;
        double optimised_length;
        CurvePoint last_point;
        bool first_in_segment;

        explicit CurveVertices(CurveBuffers& buffers)
            : points(buffers.curve_points),
              bezier_buffers(buffers.bezier_buffers),
              bspline_work(buffers.bspline_work),
              bspline_bezier(buffers.bspline_bezier),
              optimised_length(0),
              last_point(CurvePoint::zero()),
              first_in_segment(true) {}

        void begin_segment() { first_in_segment = true; }

        void append(CurvePoint point) {
            const bool shared = first_in_segment && !points.empty() && last_point == point;
            first_in_segment = false;
            if (shared) return;

            points.push_back(point);
            last_point = point;
        }
    };

    inline void subdivide_bezier(const CurvePoint* points, size_t count, CurvePoint* left, CurvePoint* right,
                                 CurvePoint* midpoints) {
        if (count == 4) {
            const CurvePoint a = (points[0] + points[1]) * 0.5f;
            const CurvePoint b = (points[1] + points[2]) * 0.5f;
            const CurvePoint c = (points[2] + points[3]) * 0.5f;
            const CurvePoint d = (a + b) * 0.5f;
            const CurvePoint e = (b + c) * 0.5f;
            const CurvePoint f = (d + e) * 0.5f;
            left[0] = points[0];
            left[1] = a;
            left[2] = d;
            left[3] = f;
            right[0] = f;
            right[1] = e;
            right[2] = c;
            right[3] = points[3];

            return;
        }

        std::copy(points, points + count, midpoints);
        for (size_t i = 0; i < count; ++i) {
            left[i] = midpoints[0];
            right[count - i - 1] = midpoints[count - i - 1];

            for (size_t j = 0; j < count - i - 1; ++j)
                midpoints[j] = (midpoints[j] + midpoints[j + 1]) * 0.5f;
        }
    }

    inline CurvePoint bezier_half_vertex(const CurvePoint* left, const CurvePoint* right, size_t count,
                                         size_t index) {
        return index < count ? left[index] : right[index - count + 1];
    }

    /// Depth-first subdivision, with reusable buffers for pending right halves.
    /// f32 coordinates converge long before 64 subdivisions.
    inline bool bezier_distance(const CurvePoint* points, size_t count, CurveVertices& curve) {
        std::vector<CurvePoint>& buffers = curve.bezier_buffers;
        buffers.resize(count * 4 + count * 64);
        CurvePoint* work = &buffers[0];
        CurvePoint* left = work + count;
        CurvePoint* right = left + count;
        CurvePoint* midpoints = right + count;
        CurvePoint* pending_store = midpoints + count;
        std::copy(points, points + count, work);

        const size_t max_depth = 64;
        CurvePoint* pending[64];
        for (size_t d = 0; d < max_depth; ++d) pending[d] = pending_store + d * count;
        size_t depth = 0;
        for (;;) {
            bool flat = true;
            for (size_t i = 1; i + 1 < count; ++i) {
                if ((work[i - 1] - work[i] * 2 + work[i + 1]).squared_length() > 0.25f) {
                    flat = false;
                    break;
                }
            }
            subdivide_bezier(work, count, left, right, midpoints);
            if (flat) {
                curve.append(work[0]);
                for (size_t i = 1; i + 1 < count; ++i) {
                    curve.append((bezier_half_vertex(left, right, count, 2 * i - 1) +
                                  bezier_half_vertex(left, right, count, 2 * i) * 2 +
                                  bezier_half_vertex(left, right, count, 2 * i + 1)) *
                                 0.25f);
                }
                if (!depth) break;
                std::copy(pending[depth - 1], pending[depth - 1] + count, work);
                --depth;
            } else {
                if (depth == max_depth) return false;
                std::copy(right, right + count, pending[depth]);
                ++depth;
                std::copy(left, left + count, work);
            }
        }
        curve.append(points[count - 1]);
        return true;
    }

    const double PI_VALUE = 3.14159265358979323846;
    const int MIN_INT = -2147483647 - 1;

    inline bool bspline_distance(const CurvePoint* points, size_t count, size_t requested_degree,
                                 CurveVertices& curve) {
        if (count < 2) {
            for (size_t i = 0; i < count; ++i) curve.append(points[i]);
            return true;
        }
        const size_t point_count = count - 1;
        const size_t degree = std::min(requested_degree, point_count);
        if (!degree) return false;
        if (degree == point_count) return bezier_distance(points, count, curve);

        std::vector<CurvePoint>& work_storage = curve.bspline_work;
        std::vector<CurvePoint>& bezier_storage = curve.bspline_bezier;
        work_storage.resize(count);
        bezier_storage.resize(degree + 1);
        CurvePoint* work = &work_storage[0];
        CurvePoint* bezier = &bezier_storage[0];
        std::copy(points, points + count, work);
        for (size_t i = 0; i < point_count - degree; ++i) {
            bezier[0] = work[i];
            for (size_t j = 0; j < degree - 1; ++j) {
                bezier[j + 1] = work[i + 1];
                for (size_t k = 1; k < degree - j; ++k) {
                    const size_t weight = std::min(k, point_count - degree - i);
                    work[i + k] = (work[i + k] * static_cast<float>(weight) + work[i + k + 1]) /
                                  static_cast<float>(weight + 1);
                }
            }
            bezier[degree] = work[i + 1];
            curve.begin_segment();
            if (!bezier_distance(bezier, degree + 1, curve)) return false;
        }
        curve.begin_segment();
        return bezier_distance(work + point_count - degree, degree + 1, curve);
    }

    inline CurvePoint catmull_point(CurvePoint a, CurvePoint b, CurvePoint c, CurvePoint d, float t) {
        const float t2 = t * t, t3 = t * t2;
        return (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t2 + (b * 3 - a - c * 3 + d) * t3) * 0.5f;
    }

    /// osu!standard's simplification of a Catmull segment's vertices. After each
    /// vertex it passes on to `curve`, it passes on the next, then skips vertices
    /// until one is more than 6 px from that one or ends a span or the segment.
    /// The length of each skipped run, less its chord, adds to `optimised_length`,
    /// which osu! counts at the start of the path's length.
    inline void catmull_distance(const CurvePoint* points, size_t count, CurveVertices& curve,
                                 bool optimise = true) {
        const int catmull_detail = 50;
        const int catmull_segment_length = catmull_detail * 2;
        const size_t total = (count - 1) * catmull_segment_length;

        bool has_last_start = false;
        CurvePoint last_start = CurvePoint::zero(), previous = CurvePoint::zero();
        double length_removed_since_start = 0;
        size_t index = 0;

        for (size_t i = 0; i + 1 < count; ++i) {
            const CurvePoint a = points[i ? i - 1 : i], b = points[i], c = points[i + 1];
            const CurvePoint d = i + 2 < count ? points[i + 2] : c * 2 - b;
            for (int sample = 0; sample < catmull_segment_length; ++sample, ++index) {
                const float t = static_cast<float>((sample + 1) / 2) / catmull_detail;
                const CurvePoint point = catmull_point(a, b, c, d, t);

                if (!optimise) {
                    curve.append(point);
                    continue;
                }

                if (!has_last_start) {
                    curve.append(point);
                    last_start = point;
                    has_last_start = true;
                    previous = point;
                    continue;
                }

                const float dist_from_start = (point - last_start).length();
                length_removed_since_start += (point - previous).length();

                if (dist_from_start > 6 || (index + 1) % catmull_segment_length == 0 || index == total - 1) {
                    curve.append(point);
                    curve.optimised_length += length_removed_since_start - dist_from_start;
                    has_last_start = false;
                    length_removed_since_start = 0;
                }
                previous = point;
            }
        }
    }

    /// Like osu!'s PathApproximator, leave a (nearly) degenerate triangle to the
    /// Bezier fallback; exactly collinear points have no circle at all.
    inline bool circular_arc_distance(const CurvePoint* points, size_t count, CurveVertices& curve) {
        const CurvePoint a = points[0], b = points[1], c = points[2];
        (void)count;
        const float collinearity = (b.y - a.y) * (c.x - a.x) - (b.x - a.x) * (c.y - a.y);
        if (std::fabs(collinearity) <= 1e-3f) return false;

        const float divisor = 2 * (a.x * (b - c).y + b.x * (c - a).y + c.x * (a - b).y);
        const CurvePoint centre =
            CurvePoint::make(a.squared_length() * (b - c).y + b.squared_length() * (c - a).y +
                                 c.squared_length() * (a - b).y,
                             a.squared_length() * (c - b).x + b.squared_length() * (a - c).x +
                                 c.squared_length() * (b - a).x) /
            divisor;
        const CurvePoint first = a - centre, last = c - centre;
        const float radius = first.length();
        const double start = std::atan2(static_cast<double>(first.y), static_cast<double>(first.x));
        double end = std::atan2(static_cast<double>(last.y), static_cast<double>(last.x));
        const double circle = 2 * PI_VALUE;
        while (end < start) end += circle;
        double range = end - start, direction = 1;

        if ((c - a).y * (b - a).x - (c - a).x * (b - a).y < 0) {
            direction = -1;
            range = circle - range;
        }

        int amount;
        if (2 * radius <= 0.1f) {
            amount = 2;
        } else {
            const double raw = std::ceil(range / (2 * std::acos(static_cast<double>(1 - 0.1f / radius))));
            int converted;
            if (raw != raw) converted = 0;
            else if (raw >= 2147483648.0) converted = 2147483647;
            else if (raw <= -2147483648.0) converted = MIN_INT;
            else converted = static_cast<int>(raw);

            amount = std::max(2, converted);
        }

        if (amount >= 1000) return false;
        for (int i = 0; i < amount; ++i) {
            const double theta = start + direction * (static_cast<double>(i) / (amount - 1)) * range;
            curve.append(centre + CurvePoint::make(static_cast<float>(std::cos(theta)),
                                                   static_cast<float>(std::sin(theta))) *
                                      radius);
        }

        return true;
    }

    /// With `optimised_length`, Catmull segments are simplified as osu!standard
    /// does (see CatmullOptimiser).
    inline bool approximate_curve_segment(const CurvePoint* points, size_t count, pppp::SliderPathType type,
                                          bool has_degree, int degree, CurveVertices& curve,
                                          bool optimise_catmull = true) {
        if (count == 1 || type == pppp::SLIDER_PATH_LINEAR ||
            (count == 2 && type != pppp::SLIDER_PATH_CATMULL)) {
            for (size_t i = 0; i < count; ++i) curve.append(points[i]);
        } else if (type == pppp::SLIDER_PATH_CATMULL) {
            catmull_distance(points, count, curve, optimise_catmull);
        } else if (type != pppp::SLIDER_PATH_PERFECT_CURVE || count != 3 ||
                   !circular_arc_distance(points, count, curve)) {
            const size_t spline_degree = has_degree ? static_cast<size_t>(degree) : count - 1;

            if (!bspline_distance(points, count, spline_degree, curve)) return false;
        }

        return true;
    }

    inline pppp::SliderPathType legacy_curve_type(const std::vector<utils::Vector2>& points,
                                                  size_t first_point, size_t point_count,
                                                  pppp::SliderPathType type) {
        if (type != pppp::SLIDER_PATH_PERFECT_CURVE) return type;
        if (point_count != 3) return pppp::SLIDER_PATH_BEZIER;

        const utils::Vector2& p0 = points[first_point];
        const utils::Vector2& p1 = points[first_point + 1];
        const utils::Vector2& p2 = points[first_point + 2];
        const float cross = (p1.y - p0.y) * (p2.x - p0.x) - (p1.x - p0.x) * (p2.y - p0.y);

        return std::fabs(cross) < 1e-3f ? pppp::SLIDER_PATH_LINEAR : type;
    }

    inline pppp::SliderPathType lazer_curve_type(size_t count, pppp::SliderPathType type) {
        return type == pppp::SLIDER_PATH_PERFECT_CURVE && count > 3 ? pppp::SLIDER_PATH_BEZIER : type;
    }

    /// Calls visit(points, vertex_count, type, continues_path) for each segment of
    /// a pre-v128 path, which has explicit ones only in lazer mode. Each segment's
    /// points end with the next one's first.
    template <typename Visit>
    inline bool for_each_legacy_segment(const CurvePoint* points, size_t count,
                                        const std::vector<pppp::SliderSegment>& segments,
                                        pppp::SliderPathType type, Visit visit) {
        if (segments.empty()) return visit(points, count, count, type, false);
        for (size_t i = 0; i < segments.size(); ++i) {
            const pppp::SliderSegment& source = segments[i];
            if (source.first_point > count || count - source.first_point < source.point_count) return false;
            const size_t end_point = i + 1 < segments.size() ? 1 : 0;
            if (!visit(points + source.first_point, source.point_count, source.point_count - end_point,
                       source.type, i > 0)) {
                return false;
            }
        }

        return true;
    }

    inline bool calculate_legacy_slider_curve(const CurvePoint* points, size_t count, size_t vertex_count,
                                              bool continues_path, pppp::SliderPathType type,
                                              CurveVertices& curve, bool optimise_catmull = true) {
        size_t begin = 0;
        for (size_t i = 1; i <= count; ++i) {
            if (i < count && (points[i] != points[i - 1] || i >= vertex_count - 1 ||
                              (type == pppp::SLIDER_PATH_CATMULL && i > 1))) {
                continue;
            }

            if (i == count || i - begin > 1) {
                const bool several_points = i - begin > 1;
                const bool after_previous_segment = continues_path && begin == 0;
                curve.first_in_segment = several_points || after_previous_segment;
                if (!approximate_curve_segment(points + begin, i - begin, type, false, 0, curve,
                                               optimise_catmull)) {
                    return false;
                }
            }

            begin = i;
        }

        return true;
    }

    inline bool calculate_lazer_slider_curve(const CurvePoint* points, size_t count,
                                             const std::vector<pppp::SliderSegment>& segments,
                                             pppp::SliderPathType type, CurveVertices& curve,
                                             bool optimise_catmull = true) {
        if (segments.empty()) {
            type = lazer_curve_type(count, type);
            size_t begin = 0;
            for (size_t i = 1; i <= count; ++i) {
                if (i < count && (points[i] != points[i - 1] || i == count - 1)) continue;
                if (i == count || i - begin > 1) {
                    curve.first_in_segment = i - begin > 1;
                    if (!approximate_curve_segment(points + begin, i - begin, type, false, 0, curve,
                                                   optimise_catmull)) {
                        return false;
                    }
                }

                begin = i;
            }

            return true;
        }

        for (size_t i = 0; i < segments.size(); ++i) {
            const pppp::SliderSegment& source = segments[i];
            if (source.first_point > count || count - source.first_point < source.point_count) return false;

            const CurvePoint* segment_points = points + source.first_point;
            const size_t segment_count = source.point_count;
            if (!segment_count) {
                curve.begin_segment();
                continue;
            }

            const pppp::SliderPathType segment_type = lazer_curve_type(segment_count, source.type);
            curve.begin_segment();
            if (!approximate_curve_segment(segment_points, segment_count, segment_type, source.degree > 0,
                                           source.degree, curve, optimise_catmull)) {
                return false;
            }
        }

        return true;
    }

    struct LegacyCurveVisitor {
        CurveVertices& curve;
        bool optimise_catmull;

        LegacyCurveVisitor(CurveVertices& c, bool o)
            : curve(c),
              optimise_catmull(o) {}

        bool operator()(const CurvePoint* points, size_t count, size_t vertex_count,
                        pppp::SliderPathType type, bool continues_path) const {
            return calculate_legacy_slider_curve(points, count, vertex_count, continues_path, type, curve,
                                                 optimise_catmull);
        }
    };

    inline void calculate_slider_path_from_relative(const std::vector<CurvePoint>& points,
                                                    const std::vector<pppp::SliderSegment>& segments,
                                                    pppp::SliderPathType curve_type, double expected_length,
                                                    bool lazer_format, std::vector<utils::Vector2>& path,
                                                    std::vector<double>& cumulative_lengths,
                                                    bool optimise_catmull, CurveBuffers& buffers) {
        if (points.empty()) return;
        const CurvePoint* data = &points[0];
        const size_t count = points.size();
        buffers.curve_points.clear();
        CurveVertices curve(buffers);

        // The first typed control point is itself a one-vertex segment in osu!.
        // Circular approximation can produce a slightly different first vertex.
        if (count > 1 && points[0] != points[1]) curve.append(points[0]);
        bool calculated;

        if (lazer_format) {
            calculated =
                calculate_lazer_slider_curve(data, count, segments, curve_type, curve, optimise_catmull);
        } else {
            LegacyCurveVisitor visitor(curve, optimise_catmull);
            calculated = for_each_legacy_segment(data, count, segments, curve_type, visitor);
        }
        if (!calculated || curve.points.empty()) return;

        const size_t vertex_count = curve.points.size();
        std::vector<double>& lengths = buffers.lengths;
        lengths.resize(vertex_count);
        lengths[0] = 0;
        // osu! starts the running length at what Catmull simplification left out,
        // so every length after the first includes it.
        double calculated_length = curve.optimised_length;
        size_t i = 1;
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        // Compute independent edge lengths in pairs, then accumulate in the original order.
        for (; i + 1 < vertex_count; i += 2) {
            __m128 previous, current;
            std::memcpy(&previous, &curve.points[i - 1], sizeof(previous));
            std::memcpy(&current, &curve.points[i], sizeof(current));
            const __m128 delta = _mm_sub_ps(current, previous);
            const __m128 squared = _mm_mul_ps(delta, delta);
            const __m128 sum = _mm_add_ps(squared, _mm_shuffle_ps(squared, squared, _MM_SHUFFLE(2, 3, 0, 1)));
            const __m128 distance = _mm_sqrt_ps(sum);
            calculated_length += _mm_cvtss_f32(distance);
            lengths[i] = calculated_length;
            calculated_length += _mm_cvtss_f32(_mm_movehl_ps(distance, distance));
            lengths[i + 1] = calculated_length;
        }
#endif
        for (; i < vertex_count; ++i) {
            calculated_length += (curve.points[i] - curve.points[i - 1]).length();
            lengths[i] = calculated_length;
        }

        size_t end = vertex_count - 1;
        const double expected = expected_length;
        if (expected > 0 && end && expected != calculated_length &&
            !(expected > calculated_length && curve.points[end] == curve.points[end - 1])) {
            while (end > 1 && lengths[end - 1] >= expected) --end;
            const CurvePoint edge = curve.points[end] - curve.points[end - 1];
            // osuTK normalises by multiplying with the length's reciprocal.
            const float scale = 1.0f / edge.length();
            curve.points[end] =
                curve.points[end - 1] + (edge * scale) * static_cast<float>(expected - lengths[end - 1]);
            lengths[end] = expected;
        }
        path.reserve(path.size() + end + 1);
        cumulative_lengths.reserve(cumulative_lengths.size() + end + 1);
        for (size_t i = 0; i <= end; ++i) {
            utils::Vector2 point;
            point.x = curve.points[i].x;
            point.y = curve.points[i].y;
            path.push_back(point);
            cumulative_lengths.push_back(lengths[i]);
        }
    }

    inline bool has_catmull_segment(const std::vector<pppp::SliderSegment>& segments,
                                    pppp::SliderPathType curve_type) {
        if (segments.empty()) return curve_type == pppp::SLIDER_PATH_CATMULL;
        for (size_t i = 0; i < segments.size(); ++i)
            if (segments[i].type == pppp::SLIDER_PATH_CATMULL) return true;

        return false;
    }

    inline void calculate_slider_path_with_buffers(const std::vector<utils::Vector2>& points,
                                                   const std::vector<pppp::SliderSegment>& segments,
                                                   pppp::SliderPathType curve_type, double expected_length,
                                                   int format_version, std::vector<utils::Vector2>& path,
                                                   std::vector<double>& cumulative_lengths,
                                                   std::vector<utils::Vector2>& undecimated_path,
                                                   std::vector<double>& undecimated_cumulative_lengths,
                                                   CurveBuffers& buffers) {
        path.clear();
        cumulative_lengths.clear();
        undecimated_path.clear();
        undecimated_cumulative_lengths.clear();

        if (points.empty()) return;

        const utils::Vector2 head = points[0];
        buffers.relative.clear();
        buffers.relative.reserve(points.size());

        for (size_t i = 0; i < points.size(); ++i)
            buffers.relative.push_back(CurvePoint::make(points[i].x - head.x, points[i].y - head.y));

        const bool lazer_format = format_version >= 128;
        calculate_slider_path_from_relative(buffers.relative, segments, curve_type, expected_length,
                                            lazer_format, path, cumulative_lengths, true, buffers);

        if (!path.empty() && has_catmull_segment(segments, curve_type)) {
            calculate_slider_path_from_relative(buffers.relative, segments, curve_type, expected_length,
                                                lazer_format, undecimated_path,
                                                undecimated_cumulative_lengths, false, buffers);
        }
    }

    inline void calculate_slider_path(const std::vector<utils::Vector2>& points,
                                      const std::vector<pppp::SliderSegment>& segments,
                                      pppp::SliderPathType curve_type, double expected_length,
                                      int format_version, std::vector<utils::Vector2>& path,
                                      std::vector<double>& cumulative_lengths,
                                      std::vector<utils::Vector2>& undecimated_path,
                                      std::vector<double>& undecimated_cumulative_lengths) {
        CurveBuffers buffers;
        calculate_slider_path_with_buffers(points, segments, curve_type, expected_length, format_version,
                                           path, cumulative_lengths, undecimated_path,
                                           undecimated_cumulative_lengths, buffers);
    }

    inline bool prepare_slider_path(const pppp::Slider& slider, int format_version,
                                    std::vector<utils::Vector2>& path,
                                    std::vector<double>& cumulative_lengths,
                                    std::vector<utils::Vector2>& undecimated_path,
                                    std::vector<double>& undecimated_cumulative_lengths,
                                    CurveBuffers& buffers) {
        calculate_slider_path_with_buffers(slider.control_points, slider.segments, slider.curve_type,
                                           slider.expected_length, format_version, path, cumulative_lengths,
                                           undecimated_path, undecimated_cumulative_lengths, buffers);
        return !path.empty();
    }
}} // namespace pppp::internal

// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

namespace pppp { namespace control_points {
    class ControlPoint {
    public:
        double time;

        explicit ControlPoint(double time_in)
            : time(time_in) {}
        virtual ~ControlPoint() {}
    };
}} // namespace pppp::control_points

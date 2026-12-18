// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

namespace pppp { namespace fruits { namespace internal {
    /// Represents the direction of a CatchDifficultyHitObject in relation to the one before it.
    /// The underlying values are based on the following diagram:
    ///
    ///      o   o   o     - example positions of a hit object
    ///       \  |  /
    ///        \ | /
    ///         \|/
    ///          o         - the previous hit object
    ///  <-------|------->
    /// -1       0       1
    ///
    /// In addition, they match the output of `sign(effective_x - last_effective_x)`.
    enum Direction { DIRECTION_LEFT = -1, DIRECTION_NONE = 0, DIRECTION_RIGHT = 1 };
}}} // namespace pppp::fruits::internal

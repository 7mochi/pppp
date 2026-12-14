// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

namespace pppp {
    /// Whose parsing behaviour to follow where osu!stable and osu!lazer read a
    /// map differently. This is independent of the map's format version: a
    /// v128 map parsed as `STABLE` is read with stable's v14 rules.
    struct Client {
        enum Value { STABLE, LAZER };
    };
} // namespace pppp

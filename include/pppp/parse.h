// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

namespace pppp {
    /// Which client's parsing rules to use when osu!stable and osu!lazer read a
    /// map differently. This does not depend on the map's format version: a
    /// v128 map parsed as `STABLE` uses stable's v14 rules.
    struct Client {
        enum Value {
            /// Use osu!stable's parsing rules.
            STABLE,
            /// Use osu!lazer's parsing rules.
            LAZER
        };
    };
} // namespace pppp

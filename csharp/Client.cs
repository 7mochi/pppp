namespace Pppp {
    /// <summary>Which client's parsing rules to use when osu!stable and osu!lazer read a map differently. This does not depend on the map's format version: a v128 map parsed as <see cref="Stable"/> uses stable's v14 rules.</summary>
    public enum Client {
        /// <summary>Use osu!stable's parsing rules.</summary>
        Stable = 0,
        /// <summary>Use osu!lazer's parsing rules.</summary>
        Lazer = 1
    }
}

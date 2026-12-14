inline nonstd::optional<pppp::SampleSet::Value> parse_sample_set(pppp_int64 value) {
    if (value < 0 || value > 3) return nonstd::optional<pppp::SampleSet::Value>();

    return nonstd::optional<pppp::SampleSet::Value>(static_cast<pppp::SampleSet::Value>(value));
}

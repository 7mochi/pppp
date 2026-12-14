inline nonstd::optional<double> parse_difficulty_rating(nonstd::string_view input, pppp::Client::Value client,
                                                        int format_version, int mode, bool circle_size) {
    if (client == pppp::Client::LAZER) {
        const nonstd::optional<double> value = utils::parse_field_float(input);
        if (!value.has_value() || circle_size) return value;

        return nonstd::optional<double>(utils::clamp(*value, 0.0, 10.0));
    }

    if (format_version < 13) {
        const nonstd::optional<pppp_int64> byte = utils::parse_field_integer(input);
        if (!byte.has_value() || *byte < 0 || *byte > 255) return nonstd::optional<double>();

        return nonstd::optional<double>(utils::clamp(static_cast<double>(*byte), 0.0, 10.0));
    }

    const nonstd::optional<double> value = utils::parse_field_float(input);
    if (!value.has_value()) return nonstd::optional<double>();

    // stable clamps as it parses, CS uses the mania key range only when
    // [General] already set mania
    if (circle_size && mode == 3) return nonstd::optional<double>(utils::clamp(*value, 1.0, 18.0));

    return nonstd::optional<double>(utils::clamp(*value, 0.0, 10.0));
}

inline bool assign_difficulty_rating(pppp::Beatmap& beatmap, nonstd::string_view input,
                                     pppp::Client::Value client, float pppp::BeatmapDifficulty::* member,
                                     bool circle_size) {
    const nonstd::optional<double> value =
        parse_difficulty_rating(input, client, beatmap.format_version, beatmap.mode, circle_size);
    if (!value.has_value()) return false;

    beatmap.difficulty.*member = static_cast<float>(*value);
    return true;
}

inline nonstd::optional<double> parse_slider_multiplier(nonstd::string_view input) {
    const nonstd::optional<double> value = utils::parse_field_double(input);
    if (value.has_value()) return nonstd::optional<double>(utils::clamp(*value, 0.4, 3.6));

    return nonstd::optional<double>();
}

inline nonstd::optional<double> parse_slider_tick_rate(nonstd::string_view input) {
    const nonstd::optional<double> value = utils::parse_field_double(input);
    if (value.has_value()) return nonstd::optional<double>(utils::clamp(*value, 0.5, 8.0));

    return nonstd::optional<double>();
}

struct DifficultySectionLine {
    pppp::Beatmap* beatmap;
    double* approach_rate;
    bool* approach_rate_seen;
    pppp::Client::Value client;

    void operator()(nonstd::string_view line) {
        KeyValue field;
        if (!split_key_value(line, field)) return;
        if (field.key == nonstd::string_view("ApproachRate")) {
            // decode supplies the final OD if no valid AR was specified
            const nonstd::optional<double> value =
                parse_difficulty_rating(field.value, client, beatmap->format_version, beatmap->mode, false);
            if (value.has_value()) {
                *approach_rate = *value;
                *approach_rate_seen = true;
            }
        } else if (field.key == nonstd::string_view("HPDrainRate")) {
            assign_difficulty_rating(*beatmap, field.value, client, &pppp::BeatmapDifficulty::drain_rate,
                                     false);
        } else if (field.key == nonstd::string_view("CircleSize")) {
            assign_difficulty_rating(*beatmap, field.value, client, &pppp::BeatmapDifficulty::circle_size,
                                     true);
        } else if (field.key == nonstd::string_view("OverallDifficulty")) {
            assign_difficulty_rating(*beatmap, field.value, client,
                                     &pppp::BeatmapDifficulty::overall_difficulty, false);
        } else if (field.key == nonstd::string_view("SliderMultiplier")) {
            const nonstd::optional<double> value = parse_slider_multiplier(field.value);
            if (value.has_value()) beatmap->difficulty.slider_multiplier = *value;
        } else if (field.key == nonstd::string_view("SliderTickRate")) {
            const nonstd::optional<double> value = parse_slider_tick_rate(field.value);
            if (value.has_value()) beatmap->difficulty.slider_tick_rate = *value;
        }
    }
};

inline const char* parse_difficulty_section(pppp::Beatmap& beatmap, double& approach_rate,
                                            bool& approach_rate_seen, const char* p, const char* end,
                                            pppp::Client::Value client) {
    DifficultySectionLine parse_line;
    parse_line.beatmap = &beatmap;
    parse_line.approach_rate = &approach_rate;
    parse_line.approach_rate_seen = &approach_rate_seen;
    parse_line.client = client;

    return for_each_section_line(p, end, parse_line, client);
}

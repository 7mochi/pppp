inline size_t set_default_velocity_presets(pppp::Beatmap& beatmap) {
    beatmap.velocity_presets.clear();
    beatmap.velocity_presets.push_back(0.75);
    beatmap.velocity_presets.push_back(1.0);
    beatmap.velocity_presets.push_back(1.5);

    return 3;
}

inline nonstd::optional<double> parse_editor_scale(nonstd::string_view input) {
    const nonstd::optional<double> value = utils::parse_field_double(input);
    if (value) return nonstd::optional<double>(std::max(0.0, *value));

    return nonstd::optional<double>();
}

inline nonstd::optional<int> parse_beat_divisor(nonstd::string_view input) {
    const nonstd::optional<pppp_int64> value = utils::parse_field_integer(input);
    if (!value) return nonstd::optional<int>();

    return nonstd::optional<int>(
        static_cast<int>(utils::clamp(*value, static_cast<pppp_int64>(1), static_cast<pppp_int64>(64))));
}

inline bool equals_ci(const char* p, const char* end, const char* word) {
    const size_t length = static_cast<size_t>(end - p);
    size_t i = 0;
    for (; i < length && word[i]; ++i)
        if (static_cast<char>(p[i] | 0x20) != word[i]) return false;

    return i == length && !word[i];
}

inline nonstd::optional<double> parse_velocity_preset(nonstd::string_view text) {
    const char* p = text.data();
    const char* end = p + text.size();
    while (p < end && utils::is_numeric_space(*p)) ++p;
    while (end > p && utils::is_numeric_space(end[-1])) --end;
    const bool negative = p < end && *p == '-';
    if (p < end && (*p == '-' || *p == '+')) ++p;
    if (equals_ci(p, end, "nan")) return nonstd::optional<double>(std::numeric_limits<double>::quiet_NaN());
    if (equals_ci(p, end, "infinity"))
        return nonstd::optional<double>(negative ? -std::numeric_limits<double>::infinity()
                                                 : std::numeric_limits<double>::infinity());
    if (p == end || !(utils::is_digit(*p) || *p == '.')) return nonstd::optional<double>();

    double value;
    const char* q = utils::parse_double(p, end, value);
    if (q != end) return nonstd::optional<double>();

    return nonstd::optional<double>(negative ? -value : value);
}

inline bool parse_velocity_presets(pppp::Beatmap& beatmap, size_t& count, bool lazer_format,
                                   nonstd::string_view input) {
    size_t parsed = 0;
    const char* p = input.data();
    const char* end = p + input.size();
    while (p < end) {
        const char* comma = find_byte(',', p, end);
        const nonstd::optional<double> value =
            parse_velocity_preset(nonstd::string_view(p, static_cast<size_t>(comma - p)));
        if (value && !lazer_format && parsed == 3) return false;
        if (value) {
            beatmap.velocity_presets.push_back(*value);
            ++parsed;
        }
        p = comma == end ? end : comma + 1;
    }
    count = parsed;

    return true;
}

struct EditorSectionLine {
    pppp::Beatmap* beatmap;
    size_t* velocity_preset_count;
    bool* velocity_presets_seen;
    bool lazer_format;

    void operator()(nonstd::string_view line) {
        KeyValue field;
        if (!split_key_value(line, field)) return;
        if (field.key == nonstd::string_view("VelocityPresets")) {
            *velocity_presets_seen = true;
            parse_velocity_presets(*beatmap, *velocity_preset_count, lazer_format, field.value);
        } else if (field.key == nonstd::string_view("Bookmarks")) {
            assign_field_text(beatmap->bookmarks, field.value);
        } else if (field.key == nonstd::string_view("DistanceSpacing")) {
            const nonstd::optional<double> value = parse_editor_scale(field.value);
            if (value) beatmap->distance_spacing = *value;
        } else if (field.key == nonstd::string_view("BeatDivisor")) {
            const nonstd::optional<int> value = parse_beat_divisor(field.value);
            if (value) beatmap->beat_divisor = *value;
        } else if (field.key == nonstd::string_view("GridSize")) {
            const nonstd::optional<pppp_int64> value = utils::parse_field_integer(field.value);
            if (value) beatmap->grid_size = static_cast<int>(*value);
        } else if (field.key == nonstd::string_view("TimelineZoom")) {
            const nonstd::optional<double> value = parse_editor_scale(field.value);
            if (value) beatmap->timeline_zoom = *value;
        }
    }
};

inline const char* parse_editor_section(pppp::Beatmap& beatmap, size_t& velocity_preset_count,
                                        bool& velocity_presets_seen, const char* p, const char* end,
                                        bool lazer_format, pppp::Client::Value client) {
    EditorSectionLine parse_line;
    parse_line.beatmap = &beatmap;
    parse_line.velocity_preset_count = &velocity_preset_count;
    parse_line.velocity_presets_seen = &velocity_presets_seen;
    parse_line.lazer_format = lazer_format;

    return for_each_section_line(p, end, parse_line, client);
}

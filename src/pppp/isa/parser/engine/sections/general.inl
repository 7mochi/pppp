inline nonstd::optional<pppp_int64> parse_mode(nonstd::string_view input) {
    const nonstd::optional<pppp_int64> value = utils::parse_field_integer(input);
    if (!value.has_value() || *value < 0 || *value > 3) return nonstd::optional<pppp_int64>();

    return value;
}

inline nonstd::optional<int> parse_countdown(nonstd::string_view input) {
    static const StringEntry<int> COUNTDOWN_ENTRIES[] = {
        StringEntry<int>("None", 0), StringEntry<int>("Normal", 1), StringEntry<int>("HalfSpeed", 2),
        StringEntry<int>("DoubleSpeed", 3)};
    static const StringLookup<int, 4> COUNTDOWN_NAMES = make_string_lookup(COUNTDOWN_ENTRIES);

    return utils::parse_legacy_enum(input, COUNTDOWN_NAMES);
}

inline nonstd::optional<pppp::SampleSet::Value> parse_field_sample_set(nonstd::string_view input) {
    static const StringEntry<int> SAMPLE_SET_ENTRIES[] = {
        StringEntry<int>("None", 0), StringEntry<int>("Normal", 1), StringEntry<int>("Soft", 2),
        StringEntry<int>("Drum", 3)};
    static const StringLookup<int, 4> SAMPLE_SET_NAMES = make_string_lookup(SAMPLE_SET_ENTRIES);

    // sample sets are choices, not flags
    if (input.find(',') != nonstd::string_view::npos) return nonstd::optional<pppp::SampleSet::Value>();

    const nonstd::optional<int> value = utils::parse_legacy_enum(input, SAMPLE_SET_NAMES);

    return value ? parse_sample_set(*value) : nonstd::optional<pppp::SampleSet::Value>();
}

// stable clamps stack leniency to [0, 1], lazer leaves any value
inline bool parse_stack_leniency(pppp::Beatmap& beatmap, nonstd::string_view input,
                                 pppp::Client::Value client) {
    const nonstd::optional<double> value = utils::parse_field_float(input);
    if (!value.has_value()) return false;

    double leniency = *value;
    if (client == pppp::Client::STABLE) leniency = utils::clamp(leniency, 0.0, 1.0);
    beatmap.stack_leniency = static_cast<float>(leniency);

    return true;
}

struct GeneralSectionLine {
    pppp::Beatmap* beatmap;
    pppp::Client::Value client;

    void operator()(nonstd::string_view line) {
        KeyValue field;
        if (!split_key_value(line, field)) return;

        // kGeneralFields order, restricted to the keys the model stores
        if (field.key == nonstd::string_view("Countdown")) {
            const nonstd::optional<int> value = parse_countdown(field.value);
            if (value.has_value()) beatmap->countdown = *value;
        } else if (field.key == nonstd::string_view("SampleSet")) {
            const nonstd::optional<pppp::SampleSet::Value> value = parse_field_sample_set(field.value);
            if (value) beatmap->sample_set = *value;
        } else if (field.key == nonstd::string_view("StackLeniency")) {
            parse_stack_leniency(*beatmap, field.value, client);
        } else if (field.key == nonstd::string_view("Mode")) {
            const nonstd::optional<pppp_int64> value = parse_mode(field.value);
            if (value.has_value()) beatmap->mode = static_cast<int>(*value);
        }
    }
};

inline const char* parse_general_section(pppp::Beatmap& beatmap, const char* p, const char* end,
                                         pppp::Client::Value client) {
    GeneralSectionLine parse_line;
    parse_line.beatmap = &beatmap;
    parse_line.client = client;

    return for_each_section_line(p, end, parse_line, client);
}

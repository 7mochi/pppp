inline nonstd::optional<pppp_int64> parse_mode(nonstd::string_view input) {
    const nonstd::optional<pppp_int64> value = parse_field_integer(input);
    if (!value.has_value() || *value < 0 || *value > 3) return nonstd::optional<pppp_int64>();

    return value;
}

// Legacy Enum.Parse accepts names, comma-separated combinations and the int32 range
inline nonstd::optional<int> parse_legacy_enum(nonstd::string_view input, const StringLookup<int, 4>& names) {
    const char* p = skip_numeric_space(input.data(), input.data() + input.size());
    const char* end = input.data() + input.size();
    while (end > p && skip_numeric_space(end - 1, end) == end) --end;
    pppp_int64 number;
    const char* q = parse_i64(p, end, number);
    if (q != p && q == end && number >= -static_cast<pppp_int64>(INT32_MAX_VALUE) - 1 &&
        number <= INT32_MAX_VALUE)
        return nonstd::optional<int>(static_cast<int>(number));

    int value = 0;
    do {
        const char* comma = find_byte(',', p, end);
        const char* part_end = comma;

        while (part_end > p && skip_numeric_space(part_end - 1, part_end) == part_end) --part_end;

        const int* named = names.find(nonstd::string_view(p, static_cast<size_t>(part_end - p)));
        if (!named) return nonstd::optional<int>();

        value |= *named;
        if (comma == end) return nonstd::optional<int>(value);

        p = skip_numeric_space(comma + 1, end);
    } while (p < end);

    return nonstd::optional<int>();
}

inline nonstd::optional<int> parse_countdown(nonstd::string_view input) {
    static const StringEntry<int> COUNTDOWN_ENTRIES[] = {
        StringEntry<int>("None", 0), StringEntry<int>("Normal", 1), StringEntry<int>("HalfSpeed", 2),
        StringEntry<int>("DoubleSpeed", 3)};
    static const StringLookup<int, 4> COUNTDOWN_NAMES = make_string_lookup(COUNTDOWN_ENTRIES);
    return parse_legacy_enum(input, COUNTDOWN_NAMES);
}

inline nonstd::optional<pppp::SampleSet::Value> parse_field_sample_set(nonstd::string_view input) {
    static const StringEntry<int> SAMPLE_SET_ENTRIES[] = {
        StringEntry<int>("None", 0), StringEntry<int>("Normal", 1), StringEntry<int>("Soft", 2),
        StringEntry<int>("Drum", 3)};
    static const StringLookup<int, 4> SAMPLE_SET_NAMES = make_string_lookup(SAMPLE_SET_ENTRIES);

    // sample sets are choices, not flags
    if (input.find(',') != nonstd::string_view::npos) return nonstd::optional<pppp::SampleSet::Value>();

    const nonstd::optional<int> value = parse_legacy_enum(input, SAMPLE_SET_NAMES);
    return value ? parse_sample_set(*value) : nonstd::optional<pppp::SampleSet::Value>();
}

// stable clamps stack leniency to [0, 1], lazer leaves any value
inline bool parse_stack_leniency(pppp::Beatmap& beatmap, nonstd::string_view input,
                                 pppp::Client::Value client) {
    const nonstd::optional<double> value = parse_field_float(input);
    if (!value.has_value()) return false;

    double leniency = *value;
    if (client == pppp::Client::STABLE) leniency = clamp_value(leniency, 0.0, 1.0);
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

struct HitObjectKind {
    enum Value { CIRCLE, SLIDER, SPINNER, HOLD, INVALID };
};

inline HitObjectKind::Value classify_hitobject_kind(unsigned type) {
    if (type & 1) return HitObjectKind::CIRCLE;
    if (type & 2) return HitObjectKind::SLIDER;
    if (type & 8) return HitObjectKind::SPINNER;
    if (type & 128) return HitObjectKind::HOLD;

    return HitObjectKind::INVALID;
}

struct CircleDetails {
    nonstd::string_view hit_sample;
};

inline nonstd::optional<CircleDetails> parse_circle_details(const char* p, const char* end) {
    if (p == end) return CircleDetails();
    if (*p != ',') return nonstd::optional<CircleDetails>();

    const nonstd::optional<nonstd::string_view> sample = parse_hit_sample(p + 1, end);
    if (!sample) return nonstd::optional<CircleDetails>();

    CircleDetails details = {*sample};
    return details;
}

struct TimedHitObjectDetails {
    double end_time;
    nonstd::string_view hit_sample;
};

inline const char* parse_end_time(pppp::Client::Value client, const char* p, const char* end, double& out) {
    if (client == pppp::Client::STABLE) {
        pppp_int64 value = 0;
        const char* next = utils::parse_osu_int(p, end, value);
        out = static_cast<double>(value);

        return next;
    }

    return utils::parse_osu_double(p, end, out);
}

inline nonstd::optional<TimedHitObjectDetails> parse_spinner_details(const char* p, const char* end,
                                                                     pppp::Client::Value client) {
    if (p == end || *p != ',') return nonstd::optional<TimedHitObjectDetails>();

    double end_time;
    const char* next = parse_end_time(client, p + 1, end, end_time);
    if (next == p + 1 || (next < end && *next != ',')) return nonstd::optional<TimedHitObjectDetails>();

    const nonstd::optional<nonstd::string_view> sample = parse_hit_sample(next < end ? next + 1 : end, end);
    if (!sample) return nonstd::optional<TimedHitObjectDetails>();

    TimedHitObjectDetails details = {end_time, *sample};
    return details;
}

inline nonstd::optional<TimedHitObjectDetails>
parse_hold_details(double start_time, const char* p, const char* end, pppp::Client::Value client) {
    if (p == end || (p + 1 == end && *p == ',')) {
        TimedHitObjectDetails details;
        details.end_time = start_time;
        return details;
    }
    if (*p != ',') return nonstd::optional<TimedHitObjectDetails>();

    double end_time = 0;
    const char* field = p + 1;
    const char* next = field;
    const unsigned digits = digit_run8(field, end);
    if (digits && digits <= static_cast<size_t>(end - field) &&
        (field + digits == end || field[digits] == ',' || field[digits] == ':')) {
        const pppp_uint64 value = swar_parse_u64(field, digits, end);
        if (value <= static_cast<pppp_uint64>((std::numeric_limits<int>::max)())) {
            end_time = static_cast<double>(value);
            next = field + digits;
        }
    }
    if (next == field) next = parse_end_time(client, field, end, end_time);
    if (next == p + 1 || (next < end && *next != ',' && *next != ':'))
        return nonstd::optional<TimedHitObjectDetails>();

    if (next < end && *next == ',') {
        TimedHitObjectDetails details;
        details.end_time = end_time;
        return details;
    }

    const nonstd::optional<nonstd::string_view> sample = parse_hit_sample(next < end ? next + 1 : end, end);
    if (!sample) return nonstd::optional<TimedHitObjectDetails>();

    TimedHitObjectDetails details = {end_time, *sample};
    return details;
}

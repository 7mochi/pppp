inline nonstd::string_view strip_quotes(nonstd::string_view v) {
    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') return v.substr(1, v.size() - 2);
    return v;
}

inline nonstd::optional<nonstd::string_view> parse_event_filename(const char* rest, const char* end) {
#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON)
    if (rest < end && static_cast<size_t>(end - rest) >= 32) {
        const unsigned commas = equal_mask32(load32(rest), broadcast_byte<','>());
        const unsigned first = trailing_zeros(commas);
        if (first < 32 && first < static_cast<size_t>(end - rest)) {
            const char* filename = rest + first + 1;
            const unsigned second = trailing_zeros(commas & (commas - 1));
            const char* next = second < 32 && second < static_cast<size_t>(end - rest)
                                   ? rest + second
                                   : find_byte(',', filename, end);

            return strip_quotes(trim(filename, next));
        }
    }
#endif
    const char* comma = find_byte(',', rest, end);
    if (comma == end) return nonstd::optional<nonstd::string_view>();

    const char* filename = comma + 1;
    const char* next = find_byte(',', filename, end);

    return strip_quotes(trim(filename, next));
}

inline void parse_background_event(pppp::Beatmap& beatmap, int, const char* rest, const char* end) {
    const nonstd::optional<nonstd::string_view> filename = parse_event_filename(rest, end);
    if (filename) assign_field_text(beatmap.background, *filename);
}

inline void parse_video_event(pppp::Beatmap& beatmap, int, const char* rest, const char* end) {
    const nonstd::optional<nonstd::string_view> filename = parse_event_filename(rest, end);
    if (filename) assign_field_text(beatmap.video, *filename);
}

inline void parse_break_event(pppp::Beatmap& beatmap, int time_offset, const char* rest, const char* end) {
    double start, stop;
    const char* q = utils::parse_osu_double(rest, end, start);
    if (q == rest || q >= end || *q != ',') return;

    // osu! ignores any fields after the end time
    const char* r = utils::parse_osu_double(q + 1, end, stop);
    if (r == q + 1 || (r != end && *r != ',')) return;

    start += time_offset;
    pppp::BreakPeriod period;
    period.start_time = start;
    period.end_time = std::max(start, stop + time_offset);
    beatmap.breaks.push_back(period);
}

typedef void (*EventHandler)(pppp::Beatmap&, int, const char*, const char*);
static const StringEntry<EventHandler> EVENT_HANDLER_ENTRIES[] = {
    StringEntry<EventHandler>("0", parse_background_event), StringEntry<EventHandler>("1", parse_video_event),
    StringEntry<EventHandler>("Video", parse_video_event), StringEntry<EventHandler>("2", parse_break_event),
    StringEntry<EventHandler>("Break", parse_break_event)};
static const StringLookup<EventHandler, sizeof(EVENT_HANDLER_ENTRIES) / sizeof(EVENT_HANDLER_ENTRIES[0])>
    EVENT_HANDLERS = make_string_lookup(EVENT_HANDLER_ENTRIES);

inline void parse_event_line(pppp::Beatmap& beatmap, const char* p, size_t len, int time_offset) {
    // storyboard commands are indented, skip them
    if (len == 0 || *p == ' ' || *p == '_') return;
    // no modeled event type starts with any other byte
    if (*p != '0' && *p != '1' && *p != '2' && *p != 'V' && *p != 'B') return;
    const char* end = p + len;
    const char* c1 = find_byte(',', p, end);
    if (c1 == end) return;

    const nonstd::string_view f0(p, static_cast<size_t>(c1 - p));
    if (const EventHandler* handler = EVENT_HANDLERS.find(f0)) (*handler)(beatmap, time_offset, c1 + 1, end);
}

struct EventsSectionLine {
    pppp::Beatmap* beatmap;
    int time_offset;

    void operator()(nonstd::string_view line) {
        parse_event_line(*beatmap, line.data(), line.size(), time_offset);
    }
};

#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON)
inline bool is_event_candidate(char c) {
    return c == '[' || c == '0' || c == '1' || c == '2' || c == 'V' || c == 'B';
}

inline const char* parse_events_section_simd(pppp::Beatmap& beatmap, const char* p, const char* end,
                                             int time_offset, pppp::Client::Value client) {
    if (p < end && is_event_candidate(*p)) {
        const char* line_end = find_line_end(p, end);
        if (*p == '[' && section_header_line(p, line_end, client)) return p;
        if (*p != '[') parse_event_line(beatmap, p, static_cast<size_t>(line_end - p), time_offset);
    }

    const char* scan = p;
    while (scan < end) {
        const Bytes32 a = load32(scan);
        const Bytes32 b = load32(scan + 32);
        pppp_uint64 endings = static_cast<pppp_uint64>(line_end_mask32(a)) |
                              (static_cast<pppp_uint64>(line_end_mask32(b)) << 32);
        while (endings) {
            const unsigned bit = trailing_zeros(endings);
            endings &= endings - 1;
            const char* line_end = scan + bit;
            if (line_end >= end) continue;
            if (*line_end == '\n' && line_end > p && line_end[-1] == '\r') continue;

            const char* next = line_end + 1;
            if (*line_end == '\r' && next < end && *next == '\n') ++next;
            if (next >= end || !is_event_candidate(*next)) continue;

            const char* next_end = find_line_end(next, end);
            if (*next == '[' && section_header_line(next, next_end, client)) return next;
            if (*next != '[')
                parse_event_line(beatmap, next, static_cast<size_t>(next_end - next), time_offset);
        }
        scan += 64;
    }

    return end;
}
#endif

inline const char* parse_events_section_scalar(pppp::Beatmap& beatmap, const char* p, const char* end,
                                               int time_offset, pppp::Client::Value client) {
    EventsSectionLine parse_line;
    parse_line.beatmap = &beatmap;
    parse_line.time_offset = time_offset;

    return for_each_section_line(p, end, parse_line, client);
}

inline const char* parse_events_section(pppp::Beatmap& beatmap, const char* p, const char* end,
                                        int time_offset, pppp::Client::Value client) {
#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON)
    return parse_events_section_simd(beatmap, p, end, time_offset, client);
#else
    return parse_events_section_scalar(beatmap, p, end, time_offset, client);
#endif
}

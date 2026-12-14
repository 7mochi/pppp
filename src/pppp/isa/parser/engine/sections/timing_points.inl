struct TimingPointsSectionLine {
    pppp::Beatmap* beatmap;
    int time_offset;
    void operator()(nonstd::string_view line) {
        pppp::TimingPoint point;
        if (parse_timing_point(line.data(), line.data() + line.size(), time_offset, point))
            beatmap->timing_points.push_back(point);
    }
};

inline const char* parse_timing_points_section(pppp::Beatmap& beatmap, const char* p, const char* end,
                                               int time_offset, pppp::Client::Value client) {
    TimingPointsSectionLine parse_line;
    parse_line.beatmap = &beatmap;
    parse_line.time_offset = time_offset;

    return for_each_section_line(p, end, parse_line, client);
}

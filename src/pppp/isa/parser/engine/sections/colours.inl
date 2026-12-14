inline nonstd::optional<unsigned> parse_colour(nonstd::string_view input) {
    unsigned rgb = 0;
    for (int i = 0; i < 3; ++i) {
        const size_t comma = input.find(',');
        const nonstd::optional<pppp_int64> component =
            utils::parse_field_integer(comma == nonstd::string_view::npos ? input : input.substr(0, comma));
        if (!component || *component < 0 || *component > 255) return nonstd::optional<unsigned>();

        rgb = (rgb << 8) | static_cast<unsigned>(*component);
        if (i < 2) {
            if (comma == nonstd::string_view::npos) return nonstd::optional<unsigned>();
            input.remove_prefix(comma + 1);
        } else if (comma != nonstd::string_view::npos &&
                   input.find(',', comma + 1) != nonstd::string_view::npos) {
            return nonstd::optional<unsigned>();
        }
    }

    return nonstd::optional<unsigned>(rgb);
}

struct ComboColourSlots {
    nonstd::optional<unsigned> colour[8];
};

struct ColoursSectionLine {
    pppp::Beatmap* beatmap;
    ComboColourSlots* slots;
    pppp::Client::Value client;

    void operator()(nonstd::string_view line) {
        if (client == pppp::Client::STABLE && (line.front() == ' ' || line.front() == '_')) return;

        const size_t comment = line.find("//");
        if (comment != nonstd::string_view::npos) line = line.substr(0, comment);
        const char* line_end = line.data() + line.size();
        const char* colon = find_byte(':', line.data(), line_end);
        const nonstd::optional<unsigned> colour =
            colon == line_end ? nonstd::optional<unsigned>() : parse_colour(trim(colon + 1, line_end));
        if (!colour) return;

        const nonstd::string_view key = trim(line.data(), colon);
        if (key.substr(0, 5) != nonstd::string_view("Combo")) return;

        if (client == pppp::Client::STABLE) {
            if (key.size() == 6 && key[5] >= '1' && key[5] <= '8') slots->colour[key[5] - '1'] = *colour;
        } else {
            const nonstd::optional<pppp_int64> index = utils::parse_field_integer(key.substr(5));
            if (index && *index >= 1 && *index <= 8) beatmap->combo_colours.push_back(*colour);
        }
    }
};

inline const char* parse_colours_section(pppp::Beatmap& beatmap, ComboColourSlots& slots, const char* p,
                                         const char* end, pppp::Client::Value client) {
    ColoursSectionLine parse_line;
    parse_line.beatmap = &beatmap;
    parse_line.slots = &slots;
    parse_line.client = client;

    return for_each_section_line(p, end, parse_line, client);
}

inline size_t list_stable_combo_colours(pppp::Beatmap& beatmap, const ComboColourSlots& slots) {
    beatmap.combo_colours.clear();
    for (int i = 0; i < 8; ++i)
        if (slots.colour[i]) beatmap.combo_colours.push_back(*slots.colour[i]);

    return beatmap.combo_colours.size();
}

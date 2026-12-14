inline void assign_field_text(std::vector<char>& out, nonstd::string_view input) {
    out.resize(input.size() + 1);
    if (!input.empty()) std::memcpy(&out[0], input.data(), input.size());
    out[input.size()] = '\0';
}

struct MetadataSectionLine {
    pppp::Beatmap* beatmap;
    void operator()(nonstd::string_view line) {
        KeyValue field;
        if (!split_key_value(line, field)) return;
        // The `kMetadataFields` order, restricted to the keys the model stores.
        if (field.key == nonstd::string_view("Title")) {
            assign_field_text(beatmap->title, field.value);
        } else if (field.key == nonstd::string_view("Artist")) {
            assign_field_text(beatmap->artist, field.value);
        } else if (field.key == nonstd::string_view("Version")) {
            assign_field_text(beatmap->version, field.value);
        } else if (field.key == nonstd::string_view("BeatmapID")) {
            const nonstd::optional<pppp_int64> value = utils::parse_field_integer(field.value);
            if (value.has_value()) beatmap->beatmap_id = *value;
        }
    }
};

inline const char* parse_metadata_section(pppp::Beatmap& beatmap, const char* p, const char* end,
                                          pppp::Client::Value client) {
    MetadataSectionLine parse_line;
    parse_line.beatmap = &beatmap;

    return for_each_section_line(p, end, parse_line, client);
}

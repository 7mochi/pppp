struct Section {
    enum Value {
        GENERAL,
        EDITOR,
        METADATA,
        DIFFICULTY,
        EVENTS,
        TIMING_POINTS,
        COLOURS,
        HIT_OBJECTS,
        UNKNOWN
    };
};

static const StringEntry<Section::Value> LAZER_SECTION_ENTRIES[] = {
    StringEntry<Section::Value>("General", Section::GENERAL),
    StringEntry<Section::Value>("Editor", Section::EDITOR),
    StringEntry<Section::Value>("Metadata", Section::METADATA),
    StringEntry<Section::Value>("Difficulty", Section::DIFFICULTY),
    StringEntry<Section::Value>("Events", Section::EVENTS),
    StringEntry<Section::Value>("TimingPoints", Section::TIMING_POINTS),
    StringEntry<Section::Value>("Colours", Section::COLOURS),
    StringEntry<Section::Value>("HitObjects", Section::HIT_OBJECTS),
    StringEntry<Section::Value>("Variables", Section::UNKNOWN),
    StringEntry<Section::Value>("Fonts", Section::UNKNOWN),
    StringEntry<Section::Value>("CatchTheBeat", Section::UNKNOWN),
    StringEntry<Section::Value>("Mania", Section::UNKNOWN)};
static const StringLookup<Section::Value, sizeof(LAZER_SECTION_ENTRIES) / sizeof(LAZER_SECTION_ENTRIES[0])>
    LAZER_SECTION_NAMES = make_string_lookup(LAZER_SECTION_ENTRIES);

static const StringEntry<Section::Value> STABLE_SECTION_ENTRIES[] = {
    StringEntry<Section::Value>("General", Section::GENERAL),
    StringEntry<Section::Value>("Editor", Section::EDITOR),
    StringEntry<Section::Value>("Metadata", Section::METADATA),
    StringEntry<Section::Value>("Difficulty", Section::DIFFICULTY),
    StringEntry<Section::Value>("Events", Section::EVENTS),
    StringEntry<Section::Value>("TimingPoints", Section::TIMING_POINTS),
    StringEntry<Section::Value>("Colours", Section::COLOURS),
    StringEntry<Section::Value>("HitObjects", Section::HIT_OBJECTS),
    StringEntry<Section::Value>("Variables", Section::UNKNOWN),
    StringEntry<Section::Value>("Unknown", Section::UNKNOWN),
    StringEntry<Section::Value>("All", Section::UNKNOWN)};
static const StringLookup<Section::Value, sizeof(STABLE_SECTION_ENTRIES) / sizeof(STABLE_SECTION_ENTRIES[0])>
    STABLE_SECTION_NAMES = make_string_lookup(STABLE_SECTION_ENTRIES);

inline Section::Value match_section(nonstd::string_view line, Section::Value current,
                                    pppp::Client::Value client) {
    if (client == pppp::Client::LAZER) {
        nonstd::string_view name = line;
        while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) name.remove_suffix(1);

        if (name.size() >= 2) name = name.substr(1, name.size() - 2);
        else name = nonstd::string_view();

        const Section::Value* section = LAZER_SECTION_NAMES.find(name);
        return section ? *section : Section::GENERAL;
    }

    size_t first = 0;
    while (first < line.size() && (line[first] == '[' || line[first] == ']')) ++first;
    if (first == line.size()) return current;

    size_t last = line.size();
    while (last > first && (line[last - 1] == '[' || line[last - 1] == ']')) --last;

    const nonstd::string_view name = line.substr(first, last - first);
    const Section::Value* section = STABLE_SECTION_NAMES.find(name);

    return section ? *section : current;
}

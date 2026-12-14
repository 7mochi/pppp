struct KeyValue {
    nonstd::string_view key;
    nonstd::string_view value;
};

inline bool split_key_value(nonstd::string_view line, KeyValue& out) {
    const char* p = line.data();
    const char* end = p + line.size();
    const char* colon = find_byte(':', p, end);
    if (colon == end) return false;

    out.key = utils::trim_whitespace(nonstd::string_view(p, static_cast<size_t>(colon - p)));
    out.value = utils::trim_whitespace(nonstd::string_view(colon + 1, static_cast<size_t>(end - colon - 1)));

    return true;
}

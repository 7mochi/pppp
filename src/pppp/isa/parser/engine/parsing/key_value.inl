struct KeyValue {
    nonstd::string_view key;
    nonstd::string_view value;
};

// UTF-8 spellings of the whitespace .NET String.Trim removes, the common
// ASCII case does not decode Unicode or allocate a replacement string
inline size_t field_space_width(nonstd::string_view text) {
    if (text.empty()) return 0;
    const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
    if (p[0] == ' ' || (p[0] >= 9 && p[0] <= 13)) return 1;
    if (text.size() >= 2 && p[0] == 0xC2 && (p[1] == 0x85 || p[1] == 0xA0)) return 2;
    if (text.size() >= 3 &&
        ((p[0] == 0xE1 && p[1] == 0x9A && p[2] == 0x80) ||
         (p[0] == 0xE2 && p[1] == 0x80 &&
          ((p[2] <= 0x8A && p[2] >= 0x80) || p[2] == 0xA8 || p[2] == 0xA9 || p[2] == 0xAF)) ||
         (p[0] == 0xE2 && p[1] == 0x81 && p[2] == 0x9F) || (p[0] == 0xE3 && p[1] == 0x80 && p[2] == 0x80))) {
        return 3;
    }

    return 0;
}

inline nonstd::string_view trim_field(nonstd::string_view text) {
    for (;;) {
        const size_t width = field_space_width(text);
        if (!width) break;
        text.remove_prefix(width);
    }
    while (!text.empty()) {
        size_t last = text.size() - 1;
        while (last && (static_cast<unsigned char>(text[last]) & 0xC0) == 0x80) --last;
        if (field_space_width(nonstd::string_view(text.data() + last, text.size() - last)) !=
            text.size() - last) {
            break;
        }
        text = nonstd::string_view(text.data(), last);
    }

    return text;
}

inline bool split_key_value(nonstd::string_view line, KeyValue& out) {
    const char* p = line.data();
    const char* end = p + line.size();
    const char* colon = find_byte(':', p, end);
    if (colon == end) return false;
    out.key = trim_field(nonstd::string_view(p, static_cast<size_t>(colon - p)));
    out.value = trim_field(nonstd::string_view(colon + 1, static_cast<size_t>(end - colon - 1)));

    return true;
}

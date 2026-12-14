struct Line {
    nonstd::string_view text;
    const char* next;
};

inline bool ignored_line(const char* p, const char* end) {
    p = utils::skip_numeric_space(p, end);

    return p == end || (end - p >= 2 && p[0] == '/' && p[1] == '/');
}

inline nonstd::string_view trim(const char* p, const char* end) {
    while (p < end && (*p == ' ' || *p == '\t')) ++p;
    while (end > p && (end[-1] == ' ' || end[-1] == '\t')) --end;

    return nonstd::string_view(p, static_cast<size_t>(end - p));
}

inline const char* after_line_ending(const char* line_end, const char* end) {
    if (line_end == end) return end;
    const char* next = line_end + 1;

    return *line_end == '\r' && next < end && *next == '\n' ? next + 1 : next;
}

inline Line read_line(const char* p, const char* end) {
    const char* line_end = find_line_end(p, end);
    Line line;
    line.text = nonstd::string_view(p, static_cast<size_t>(line_end - p));
    line.next = after_line_ending(line_end, end);

    return line;
}

// stable parses any line starting with '[' as a section header, even one
// naming no section, lazer also requires the closing ']', so a stray '[' in a
// malformed record does not end its section
inline bool section_header_line(const char* p, const char* end, pppp::Client::Value client) {
    if (p == end || *p != '[') return false;
    if (client == pppp::Client::STABLE) return true;
    while (end > p && (end[-1] == ' ' || end[-1] == '\t')) --end;

    return end - p >= 2 && end[-1] == ']';
}

// consume a section body, leaving its next header for the document parser,
// parse_line is a functor taking a nonstd::string_view
template <typename ParseLine>
inline const char* for_each_section_line(const char* p, const char* end, ParseLine& parse_line,
                                         pppp::Client::Value client) {
    while (p < end) {
        if (*p == '\r' || *p == '\n') {
            ++p;
            continue;
        }
        const Line line = read_line(p, end);
        if (section_header_line(p, p + line.text.size(), client)) break;
        if (!ignored_line(p, p + line.text.size())) parse_line(line.text);
        p = line.next;
    }

    return p;
}

inline const char* skip_section(const char* p, const char* end, pppp::Client::Value client) {
    const char* header = find_byte('[', p, end);
    // a bracket inside a value is not a section, nor is an incomplete lazer header
    while (header < end) {
        if (header == p || header[-1] == '\n' || header[-1] == '\r') {
            const Line line = read_line(header, end);
            if (section_header_line(header, header + line.text.size(), client)) return header;
        }
        header = find_byte('[', header + 1, end);
    }

    return end;
}

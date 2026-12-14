// UTF-8 spellings of the whitespace .NET String.Trim removes. The common ASCII
// case does not decode Unicode or allocate a replacement string.

#pragma once

#include "nonstd/string_view.hpp"

#include <cstddef>

namespace pppp { namespace utils {
    inline size_t whitespace_width(nonstd::string_view text) {
        if (text.empty()) return 0;
        const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
        if (p[0] == ' ' || (p[0] >= 9 && p[0] <= 13)) return 1;
        if (text.size() >= 2 && p[0] == 0xC2 && (p[1] == 0x85 || p[1] == 0xA0)) return 2;
        if (text.size() >= 3 &&
            ((p[0] == 0xE1 && p[1] == 0x9A && p[2] == 0x80) ||
             (p[0] == 0xE2 && p[1] == 0x80 &&
              ((p[2] <= 0x8A && p[2] >= 0x80) || p[2] == 0xA8 || p[2] == 0xA9 || p[2] == 0xAF)) ||
             (p[0] == 0xE2 && p[1] == 0x81 && p[2] == 0x9F) ||
             (p[0] == 0xE3 && p[1] == 0x80 && p[2] == 0x80))) {
            return 3;
        }

        return 0;
    }

    inline nonstd::string_view trim_whitespace(nonstd::string_view text) {
        for (;;) {
            const size_t width = whitespace_width(text);
            if (!width) break;
            text.remove_prefix(width);
        }
        while (!text.empty()) {
            size_t last = text.size() - 1;
            while (last && (static_cast<unsigned char>(text[last]) & 0xC0) == 0x80) --last;
            if (whitespace_width(nonstd::string_view(text.data() + last, text.size() - last)) !=
                text.size() - last) {
                break;
            }
            text = nonstd::string_view(text.data(), last);
        }

        return text;
    }
}} // namespace pppp::utils

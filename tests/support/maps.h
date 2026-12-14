#pragma once

#include "pppp/beatmap.h"

#include <doctest.h>

namespace pppp { namespace test {
    inline void load(pppp::Beatmap& beatmap, const char* path) {
        INFO(path);

        const pppp::Status status = beatmap.load_file(path, pppp::Client::LAZER);
        const char* message = status.message();

        INFO(message);
        REQUIRE(status.ok());
    }
}} // namespace pppp::test

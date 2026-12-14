#pragma once

namespace pppp {
    struct StatusCode {
        enum Value {
            OK = 0,
            INVALID_ARGUMENT,
            ALLOCATION,
            PARSE,
            NO_SLIDER_PATH_BACKEND,
            SLIDER_PATH,
            INTERNAL,
            UNLOADABLE
        };
    };

    class Status {
    public:
        Status(StatusCode::Value code = StatusCode::OK)
            : value(code),
              line_number(0) {}
        Status(StatusCode::Value code, int line)
            : value(code),
              line_number(line) {}

        bool ok() const { return value == StatusCode::OK; }
        StatusCode::Value code() const { return value; }
        int line() const { return line_number; }
        const char* message() const {
            switch (value) {
                case StatusCode::OK: return "no error";
                case StatusCode::INVALID_ARGUMENT: return "invalid argument";
                case StatusCode::ALLOCATION: return "out of memory";
                case StatusCode::PARSE: return "cannot parse the beatmap";
                case StatusCode::NO_SLIDER_PATH_BACKEND: return "no slider path backend";
                case StatusCode::SLIDER_PATH: return "a slider path could not be computed";
                case StatusCode::INTERNAL: return "internal error";
                case StatusCode::UNLOADABLE: return "the target client cannot load the beatmap";
                default: return "unknown error";
            }
        }

    private:
        StatusCode::Value value;
        int line_number;
    };
} // namespace pppp

#pragma once

namespace pppp {
    /// A pp++ status code.
    struct StatusCode {
        enum Value { OK = 0, INVALID_ARGUMENT, ALLOCATION, PARSE, SLIDER_PATH, INTERNAL, UNLOADABLE };
    };

    /// A pp++ operation result.
    class Status {
    public:
        Status(StatusCode::Value code = StatusCode::OK)
            : value(code),
              line_number(0) {}
        Status(StatusCode::Value code, int line)
            : value(code),
              line_number(line) {}

        /// Whether the operation succeeded.
        bool ok() const { return value == StatusCode::OK; }
        /// The status code.
        StatusCode::Value code() const { return value; }
        /// The line number for parse errors.
        int line() const { return line_number; }
        /// A human-readable status message.
        const char* message() const {
            switch (value) {
                case StatusCode::OK: return "no error";
                case StatusCode::INVALID_ARGUMENT: return "invalid argument";
                case StatusCode::ALLOCATION: return "out of memory";
                case StatusCode::PARSE: return "cannot parse the beatmap";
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

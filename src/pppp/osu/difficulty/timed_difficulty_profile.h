// Temporary profiling for osu!standard timed difficulty.
#ifndef PPPP_OSU_TIMED_DIFFICULTY_PROFILE_H
#define PPPP_OSU_TIMED_DIFFICULTY_PROFILE_H

#include "pppp/utils/logistic_sum.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <time.h>
#endif

namespace pppp { namespace osu { namespace difficulty {
    class TimedDifficultyProfile {
    public:
        enum Stage {
            BUILD,
            SETUP,
            PEPPY,
            PREPROCESS,
            PROCESS,
            PROCESS_AIM,
            PROCESS_AIM_NO_SLIDERS,
            PROCESS_SPEED,
            PROCESS_READING,
            PROCESS_FLASHLIGHT,
            ATTRIBUTES,
            AIM,
            AIM_NO_SLIDERS,
            SPEED,
            READING,
            AIM_COUNTS,
            SPEED_COUNTS,
            READING_COUNTS,
            SPEED_RELEVANT,
            AIM_SLIDER_COUNTS,
            SPEED_SLIDER_COUNTS,
            DIFFICULT_SLIDERS,
            RATINGS,
            FLASHLIGHT,
            STAR_RATING,
            OBJECT_COUNTS,
            TICKS,
            ASSIGN,
            NESTED_SCORE,
            SIMULATE,
            OUTPUT,
            STAGE_COUNT
        };

        TimedDifficultyProfile()
            : started(0.0) {
            output_path[0] = '\0';
#if defined(_WIN32)
            frequency = 0.0;
#endif
            const char* path = std::getenv("PPPP_TIMED_PROFILE");
            if (!path || !*path) {
                return;
            }
            std::strncpy(output_path, path, sizeof(output_path) - 1);
            output_path[sizeof(output_path) - 1] = '\0';
#if defined(_WIN32)
            LARGE_INTEGER value;
            if (QueryPerformanceFrequency(&value) && value.QuadPart > 0) {
                frequency = static_cast<double>(value.QuadPart);
            }
#endif
            started = now();
        }

        bool enabled() const { return output_path[0] != '\0'; }

        double now() const {
#if defined(_WIN32)
            LARGE_INTEGER counter;
            if (frequency > 0.0 && QueryPerformanceCounter(&counter)) {
                return static_cast<double>(counter.QuadPart) * 1000.0 / frequency;
            }
#elif defined(CLOCK_MONOTONIC)
            struct timespec ts;
            if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
                return static_cast<double>(ts.tv_sec) * 1000.0 + ts.tv_nsec / 1000000.0;
            }
#endif
            return static_cast<double>(std::clock()) * 1000.0 / CLOCKS_PER_SEC;
        }

        class Timer {
        public:
            explicit Timer(TimedDifficultyProfile* profile_in)
                : profile(profile_in),
                  started(profile ? profile->now() : 0.0) {}

            void mark(Stage stage) {
                if (!profile) {
                    return;
                }
                double ended = profile->now();
                double elapsed = ended - started;
                Entry& entry = profile->entries[stage];
                entry.total += elapsed;
                if (elapsed > entry.maximum) {
                    entry.maximum = elapsed;
                }
                entry.calls++;
                started = ended;
            }

        private:
            TimedDifficultyProfile* profile;
            double started;
        };

        void write(size_t objects, size_t difficulty_objects, size_t mod_count) const {
            if (!enabled()) {
                return;
            }
            double total = now() - started;
            static const char* const names[STAGE_COUNT] = {
                "Build playable beatmap",
                "Skill setup / output reservation",
                "Legacy score base multiplier",
                "Difficulty hit object preprocessing",
                "Skill processing (inclusive)",
                "  Process aim",
                "  Process aim (no sliders)",
                "  Process speed",
                "  Process reading",
                "  Process flashlight",
                "Attribute aggregation (inclusive)",
                "  Aim difficulty value",
                "  Aim difficulty value (no sliders)",
                "  Speed difficulty value",
                "  Reading difficulty value",
                "  Aim difficult strain count",
                "  Speed difficult strain count",
                "  Reading difficult note count",
                "  Speed relevant object count",
                "  Aim weighted slider factor",
                "  Speed weighted slider factor",
                "  Aim difficult slider count",
                "  Aim, speed and reading ratings",
                "  Flashlight difficulty value",
                "  Base performance / star rating",
                "  Circle, slider and spinner counts",
                "  Large tick / max combo counts",
                "  Attribute field assignment",
                "  Nested score per object",
                "  Legacy score simulation",
                "Append timed output",
            };
            std::FILE* file = std::fopen(output_path, "a");
            if (!file) {
                std::fprintf(stderr, "PPPP: could not open timed difficulty profile: %s\n", output_path);
                return;
            }
            std::fprintf(file, "\nPPPP osu!standard timed difficulty profile\n");
            std::fprintf(file, "Objects: %lu, processed difficulty objects: %lu, mods: %lu\n",
                         static_cast<unsigned long>(objects), static_cast<unsigned long>(difficulty_objects),
                         static_cast<unsigned long>(mod_count));
            std::fprintf(file, "Total: %.3f ms (native core, excludes parser and binding marshaling)\n",
                         total);
            utils::write_math_profile(file);
            std::fprintf(file, "Indented rows are included in their parent; do not sum all rows.\n");
            std::fprintf(file, "%-44s %12s %12s %10s %9s\n", "Stage", "Total ms", "Max ms", "Calls",
                         "% total");
            for (int i = 0; i < STAGE_COUNT; i++) {
                const Entry& entry = entries[i];
                std::fprintf(file, "%-44s %12.3f %12.3f %10lu %8.2f%%\n", names[i], entry.total,
                             entry.maximum, static_cast<unsigned long>(entry.calls),
                             total > 0.0 ? entry.total / total * 100.0 : 0.0);
            }
            std::fclose(file);
        }

    private:
        struct Entry {
            double total;
            double maximum;
            size_t calls;

            Entry()
                : total(0.0),
                  maximum(0.0),
                  calls(0) {}
        };

        Entry entries[STAGE_COUNT];
        char output_path[4096];
        double started;
#if defined(_WIN32)
        double frequency;
#endif
    };
}}} // namespace pppp::osu::difficulty

#endif

#pragma once

#include "pppp/beatmap.h"
#include "pppp/difficulty.h"
#include "pppp/mods.h"
#include "pppp/rulesets/fruits/performance.h"
#include "pppp/rulesets/mania/performance.h"
#include "pppp/rulesets/osu/performance.h"
#include "pppp/rulesets/taiko/performance.h"
#include "pppp/score.h"
#include "pppp/status.h"

namespace pppp {
    /// The per-mode performance attributes, tagged by ruleset. Same accessor
    /// shape as `DifficultyAttributes`, with `total()` for the common field.
    class PerformanceAttributes {
    public:
        PerformanceAttributes()
            : value() {}
        PerformanceAttributes(const osu::PerformanceAttributes& attributes)
            : value(attributes) {}
        PerformanceAttributes(const taiko::PerformanceAttributes& attributes)
            : value(attributes) {}
        PerformanceAttributes(const fruits::PerformanceAttributes& attributes)
            : value(attributes) {}
        PerformanceAttributes(const mania::PerformanceAttributes& attributes)
            : value(attributes) {}

        RulesetId::Value ruleset() const {
            if (nonstd::holds_alternative<taiko::PerformanceAttributes>(value)) return RulesetId::TAIKO;
            if (nonstd::holds_alternative<fruits::PerformanceAttributes>(value)) return RulesetId::FRUITS;
            if (nonstd::holds_alternative<mania::PerformanceAttributes>(value)) return RulesetId::MANIA;

            return RulesetId::OSU;
        }

        double total() const {
            if (const osu::PerformanceAttributes* v = osu()) return v->total;
            if (const taiko::PerformanceAttributes* v = taiko()) return v->total;
            if (const fruits::PerformanceAttributes* v = fruits()) return v->total;
            if (const mania::PerformanceAttributes* v = mania()) return v->total;

            return 0.0;
        }

        const osu::PerformanceAttributes* osu() const {
            return nonstd::get_if<osu::PerformanceAttributes>(&value);
        }

        const taiko::PerformanceAttributes* taiko() const {
            return nonstd::get_if<taiko::PerformanceAttributes>(&value);
        }

        const fruits::PerformanceAttributes* fruits() const {
            return nonstd::get_if<fruits::PerformanceAttributes>(&value);
        }

        const mania::PerformanceAttributes* mania() const {
            return nonstd::get_if<mania::PerformanceAttributes>(&value);
        }

    private:
        nonstd::variant<osu::PerformanceAttributes, taiko::PerformanceAttributes,
                        fruits::PerformanceAttributes, mania::PerformanceAttributes>
            value;
    };

    /// Performance calculator on maps of any mode.
    class Performance {
    public:
        explicit Performance(const Beatmap& map);

        Performance(const Beatmap& map, const DifficultyAttributes& attributes);

        /// Use the given difficulty attributes.
        Performance& attributes(const DifficultyAttributes& attributes);

        /// Specify mods.
        Performance& mods(const Mods& mods);

        /// Specify the maximum combo achieved by the score.
        Performance& combo(int combo);

        /// Specify the score's accuracy.
        Performance& accuracy(double accuracy);

        /// Specify the number of misses.
        Performance& misses(int misses);

        /// Specify the score.
        Performance& score(const ScoreInfo& score);

        /// Calculate a score's performance.
        Status calculate(PerformanceAttributes& out) const;

    private:
        const Beatmap* beatmap;
        DifficultyAttributes difficulty_attributes;
        bool has_attributes;
        Mods mod_list;
        bool has_mods;
        ScoreInfo score_state;
        bool has_combo;
        bool has_accuracy;
        bool has_misses;
        int combo_value;
        double accuracy_value;
        int misses_value;
    };

    inline Performance::Performance(const Beatmap& map)
        : beatmap(&map),
          difficulty_attributes(),
          has_attributes(false),
          mod_list(),
          has_mods(false),
          score_state(),
          has_combo(false),
          has_accuracy(false),
          has_misses(false),
          combo_value(0),
          accuracy_value(0.0),
          misses_value(0) {}

    inline Performance::Performance(const Beatmap& map, const DifficultyAttributes& attributes)
        : beatmap(&map),
          difficulty_attributes(attributes),
          has_attributes(true),
          mod_list(),
          has_mods(false),
          score_state(),
          has_combo(false),
          has_accuracy(false),
          has_misses(false),
          combo_value(0),
          accuracy_value(0.0),
          misses_value(0) {}

    inline Performance& Performance::attributes(const DifficultyAttributes& attributes) {
        difficulty_attributes = attributes;
        has_attributes = true;
        return *this;
    }

    inline Performance& Performance::mods(const Mods& mods) {
        mod_list = mods;
        has_mods = true;
        return *this;
    }

    inline Performance& Performance::combo(int combo) {
        has_combo = true;
        combo_value = combo;
        return *this;
    }

    inline Performance& Performance::accuracy(double accuracy) {
        has_accuracy = true;
        accuracy_value = accuracy;
        return *this;
    }

    inline Performance& Performance::misses(int misses) {
        has_misses = true;
        misses_value = misses;
        return *this;
    }

    inline Performance& Performance::score(const ScoreInfo& score) {
        score_state = score;
        return *this;
    }

    inline Status Performance::calculate(PerformanceAttributes& out) const {
        out = PerformanceAttributes();
        if (!beatmap) return Status(StatusCode::INVALID_ARGUMENT);

        ScoreInfo score = score_state;
        if (has_mods) score.mods = mod_list;
        if (has_combo) score.max_combo = combo_value;
        if (has_accuracy) score.accuracy = accuracy_value;
        if (has_misses) score.statistics[HIT_RESULT_MISS] = misses_value;

        DifficultyAttributes attributes = difficulty_attributes;
        if (!has_attributes) {
            const Status status = Difficulty().mods(score.mods).calculate(*beatmap, attributes);
            if (!status.ok()) return status;
        }

        return ruleset(attributes.ruleset()).performance(*beatmap, attributes, score, out);
    }
} // namespace pppp

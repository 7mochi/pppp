#include "pppp/ruleset.h"

#include "pppp/difficulty.h"
#include "pppp/performance.h"
#include "pppp/ruleset_singleton.h"
#include "pppp/rulesets/mania/difficulty/calculator.h"
#include "pppp/rulesets/mania/performance/calculator.h"

namespace pppp {
    namespace {
        class ManiaRuleset : public Ruleset {
        public:
            RulesetId::Value id() const { return RulesetId::MANIA; }

            Status difficulty(const Beatmap& beatmap, const Mods& mods, DifficultyAttributes& out) const {
                mania::DifficultyAttributes attributes;
                const Status status =
                    mania::internal::calculate_difficulty(attributes, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
                out = DifficultyAttributes(attributes);
                return Status();
            }

            Status calculate_summary(const Beatmap& beatmap, const Mods& mods, DifficultySummary& out) const {
                return mania::internal::calculate_summary(out.star_rating, out.max_combo, beatmap,
                                                          mods.data(), mods.size());
            }

            Status timed_difficulty(const Beatmap& beatmap, const Mods& mods,
                                    std::vector<TimedDifficultyAttributes>& out) const {
                std::vector<double> times;
                std::vector<mania::DifficultyAttributes> attributes;
                const Status status = mania::internal::calculate_timed_difficulty(times, attributes, beatmap,
                                                                                  mods.data(), mods.size());
                if (!status.ok()) return status;

                out.clear();
                out.reserve(times.size());
                for (size_t i = 0; i < times.size(); i++) {
                    TimedDifficultyAttributes entry;
                    entry.time = times[i];
                    entry.attributes = DifficultyAttributes(attributes[i]);
                    out.push_back(entry);
                }
                return Status();
            }

            Status strains(const Beatmap& beatmap, const Mods& mods, Strains& out) const {
                mania::Strains result;
                const Status status =
                    mania::internal::calculate_strains(result, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
                out = Strains(result);
                return Status();
            }

            Status calculate_mania_rate_star_ratings(const Beatmap& beatmap, unsigned key_mod,
                                                     double* stars) const {
                return mania::internal::calculate_rate_star_ratings(stars, beatmap, key_mod);
            }

            Status performance(const Beatmap& beatmap, const DifficultyAttributes& difficulty,
                               const ScoreInfo& score, PerformanceAttributes& out) const {
                const mania::DifficultyAttributes* attributes = difficulty.mania();
                if (!attributes) return Status(StatusCode::INVALID_ARGUMENT);

                mania::PerformanceAttributes result;
                const Status status =
                    mania::internal::calculate_performance(result, score, *attributes, beatmap);
                if (!status.ok()) return status;
                out = PerformanceAttributes(result);
                return Status();
            }
        };
    } // namespace

    namespace shared {
        template <>
        const Ruleset& get_const_instance<RulesetId::MANIA>() {
            static const ManiaRuleset ruleset;
            return ruleset;
        }
    } // namespace shared
} // namespace pppp

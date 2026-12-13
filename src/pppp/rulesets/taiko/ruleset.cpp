#include "pppp/ruleset.h"

#include "pppp/difficulty.h"
#include "pppp/performance.h"
#include "pppp/ruleset_singleton.h"
#include "pppp/rulesets/taiko/difficulty/calculator.h"
#include "pppp/rulesets/taiko/performance/calculator.h"

namespace pppp {
    namespace {
        class TaikoRuleset : public Ruleset {
        public:
            RulesetId::Value id() const { return RulesetId::TAIKO; }

            Status difficulty(const Beatmap& beatmap, const Mods& mods, DifficultyAttributes& out) const {
                taiko::DifficultyAttributes attributes;
                const Status status =
                    taiko::internal::calculate_difficulty(attributes, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
                out = DifficultyAttributes(attributes);
                return Status();
            }

            Status calculate_summary(const Beatmap& beatmap, const Mods& mods, DifficultySummary& out) const {
                return taiko::internal::calculate_summary(out.star_rating, out.max_combo, beatmap,
                                                          mods.data(), mods.size());
            }

            Status timed_difficulty(const Beatmap& beatmap, const Mods& mods,
                                    std::vector<TimedDifficultyAttributes>& out) const {
                std::vector<double> times;
                std::vector<taiko::DifficultyAttributes> attributes;
                const Status status = taiko::internal::calculate_timed_difficulty(times, attributes, beatmap,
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
                taiko::Strains result;
                const Status status =
                    taiko::internal::calculate_strains(result, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
                out = Strains(result);
                return Status();
            }

            Status calculate_taiko_mod_group_star_ratings(const Beatmap& beatmap, double* stars) const {
                return taiko::internal::calculate_mod_group_star_ratings(stars, beatmap);
            }

            Status performance(const Beatmap& beatmap, const DifficultyAttributes& difficulty,
                               const ScoreInfo& score, PerformanceAttributes& out) const {
                const taiko::DifficultyAttributes* attributes = difficulty.taiko();
                if (!attributes) return Status(StatusCode::INVALID_ARGUMENT);

                taiko::PerformanceAttributes result;
                const Status status =
                    taiko::internal::calculate_performance(result, score, *attributes, beatmap);
                if (!status.ok()) return status;
                out = PerformanceAttributes(result);
                return Status();
            }
        };
    } // namespace

    namespace shared {
        template <>
        const Ruleset& get_const_instance<RulesetId::TAIKO>() {
            static const TaikoRuleset ruleset;
            return ruleset;
        }
    } // namespace shared
} // namespace pppp

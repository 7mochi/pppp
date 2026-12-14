#include "pppp/ruleset.h"

#include "pppp/difficulty.h"
#include "pppp/performance.h"
#include "pppp/ruleset_singleton.h"
#include "pppp/rulesets/osu/difficulty/calculator.h"
#include "pppp/rulesets/osu/performance/calculator.h"

namespace pppp {
    namespace {
        class OsuRuleset : public Ruleset {
        public:
            RulesetId::Value id() const { return RulesetId::OSU; }

            Status difficulty(const Beatmap& beatmap, const Mods& mods, DifficultyAttributes& out) const {
                osu::DifficultyAttributes attributes;
                const Status status =
                    osu::internal::calculate_difficulty(attributes, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
                out = DifficultyAttributes(attributes);
                return Status();
            }

            Status calculate_summary(const Beatmap& beatmap, const Mods& mods, DifficultySummary& out) const {
                return osu::internal::calculate_summary(out.star_rating, out.max_combo, beatmap, mods.data(),
                                                        mods.size());
            }

            Status timed_difficulty(const Beatmap& beatmap, const Mods& mods,
                                    std::vector<TimedDifficultyAttributes>& out) const {
                std::vector<double> times;
                std::vector<osu::DifficultyAttributes> attributes;
                const Status status = osu::internal::calculate_timed_difficulty(times, attributes, beatmap,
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
                osu::Strains result;
                const Status status =
                    osu::internal::calculate_strains(result, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
                out = Strains(result);
                return Status();
            }

            Status calculate_osu_visibility_star_ratings(const Beatmap& beatmap, unsigned base_mods,
                                                         double* stars) const {
                return osu::internal::calculate_visibility_star_ratings(stars, beatmap, base_mods);
            }

            Status calculate_osu_rate_visibility_star_ratings(const Beatmap& beatmap, unsigned difficulty_mod,
                                                              double* stars) const {
                return osu::internal::calculate_rate_visibility_star_ratings(stars, beatmap, difficulty_mod);
            }

            Status performance(const Beatmap& beatmap, const DifficultyAttributes& difficulty,
                               const ScoreInfo& score, PerformanceAttributes& out) const {
                const osu::DifficultyAttributes* attributes = difficulty.osu();
                if (!attributes) return Status(StatusCode::INVALID_ARGUMENT);

                osu::PerformanceAttributes result;
                const Status status =
                    osu::internal::calculate_performance(result, score, *attributes, beatmap);
                if (!status.ok()) return status;
                out = PerformanceAttributes(result);
                return Status();
            }
        };
    } // namespace

    namespace shared {
        template <>
        const Ruleset& get_const_instance<RulesetId::OSU>() {
            static const OsuRuleset ruleset;
            return ruleset;
        }
    } // namespace shared
} // namespace pppp

#include "pppp/ruleset.h"

#include "pppp/difficulty.h"
#include "pppp/performance.h"
#include "pppp/ruleset_singleton.h"
#include "pppp/rulesets/fruits/difficulty/calculator.h"
#include "pppp/rulesets/fruits/performance/calculator.h"

namespace pppp {
    namespace {
        const Mod* mods_of(const DifficultyRequest& request) {
            return request.mods ? request.mods->data() : 0;
        }

        size_t mod_count_of(const DifficultyRequest& request) {
            return request.mods ? request.mods->size() : 0;
        }

        class FruitsRuleset : public Ruleset {
        public:
            RulesetId::Value id() const { return RulesetId::FRUITS; }

            Status difficulty(const DifficultyRequest& request, DifficultyResult& out) const {
                fruits::DifficultyAttributes attributes;
                const Status status = fruits::internal::calculate_difficulty(
                    attributes, *request.beatmap, mods_of(request), mod_count_of(request));
                if (!status.ok()) return status;
                out = DifficultyResult(attributes);
                return Status();
            }

            Status calculate_summary(const DifficultyRequest& request, DifficultySummary& out) const {
                return fruits::internal::calculate_summary(out.star_rating, out.max_combo, *request.beatmap,
                                                           mods_of(request), mod_count_of(request));
            }

            Status timed_difficulty(const DifficultyRequest& request,
                                    std::vector<TimedDifficultyAttributes>& out) const {
                std::vector<double> times;
                std::vector<fruits::DifficultyAttributes> attributes;
                const Status status = fruits::internal::calculate_timed_difficulty(
                    times, attributes, *request.beatmap, mods_of(request), mod_count_of(request));
                if (!status.ok()) return status;

                out.clear();
                out.reserve(times.size());
                for (size_t i = 0; i < times.size(); i++) {
                    TimedDifficultyAttributes entry;
                    entry.time = times[i];
                    entry.attributes = DifficultyResult(attributes[i]);
                    out.push_back(entry);
                }
                return Status();
            }

            Status strains(const DifficultyRequest& request, Strains& out) const {
                fruits::Strains result;
                const Status status = fruits::internal::calculate_strains(
                    result, *request.beatmap, mods_of(request), mod_count_of(request));
                if (!status.ok()) return status;
                out = Strains(result);
                return Status();
            }

            Status performance(const PerformanceRequest& request, PerformanceResult& out) const {
                const fruits::DifficultyAttributes* attributes = request.difficulty->fruits();
                if (!attributes) return Status(StatusCode::INVALID_ARGUMENT);

                fruits::PerformanceAttributes result;
                const Status status = fruits::internal::calculate_performance(result, *request.score,
                                                                              *attributes, *request.beatmap);
                if (!status.ok()) return status;
                out = PerformanceResult(result);
                return Status();
            }
        };
    } // namespace

    namespace shared {
        template <>
        const Ruleset& get_const_instance<RulesetId::FRUITS>() {
            static const FruitsRuleset ruleset;
            return ruleset;
        }
    } // namespace shared
} // namespace pppp

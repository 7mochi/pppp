#include "pppp/ruleset.h"

#include "pppp/difficulty.h"
#include "pppp/performance.h"
#include "pppp/ruleset_singleton.h"
#include "pppp/rulesets/mania/difficulty/calculator.h"
#include "pppp/rulesets/mania/performance/calculator.h"

namespace pppp {
    namespace {
        const Mod* mods_of(const DifficultyRequest& request) {
            return request.mods ? request.mods->data() : 0;
        }

        size_t mod_count_of(const DifficultyRequest& request) {
            return request.mods ? request.mods->size() : 0;
        }

        class ManiaRuleset : public Ruleset {
        public:
            RulesetId::Value id() const { return RulesetId::MANIA; }

            Status difficulty(const DifficultyRequest& request, DifficultyResult& out) const {
                mania::DifficultyAttributes attributes;
                const Status status = mania::internal::calculate_difficulty(
                    attributes, *request.beatmap, mods_of(request), mod_count_of(request));
                if (!status.ok()) return status;
                out = DifficultyResult(attributes);
                return Status();
            }

            Status calculate_summary(const DifficultyRequest& request, DifficultySummary& out) const {
                return mania::internal::calculate_summary(out.star_rating, out.max_combo, *request.beatmap,
                                                          mods_of(request), mod_count_of(request));
            }

            Status timed_difficulty(const DifficultyRequest& request,
                                    std::vector<TimedDifficultyAttributes>& out) const {
                std::vector<double> times;
                std::vector<mania::DifficultyAttributes> attributes;
                const Status status = mania::internal::calculate_timed_difficulty(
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
                mania::Strains result;
                const Status status = mania::internal::calculate_strains(
                    result, *request.beatmap, mods_of(request), mod_count_of(request));
                if (!status.ok()) return status;
                out = Strains(result);
                return Status();
            }

            Status performance(const PerformanceRequest& request, PerformanceResult& out) const {
                const mania::DifficultyAttributes* attributes = request.difficulty->mania();
                if (!attributes) return Status(StatusCode::INVALID_ARGUMENT);

                mania::PerformanceAttributes result;
                const Status status = mania::internal::calculate_performance(result, *request.score,
                                                                             *attributes, *request.beatmap);
                if (!status.ok()) return status;
                out = PerformanceResult(result);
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

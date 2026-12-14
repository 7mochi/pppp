#include "pppp/ruleset_singleton.h"

#include <cstddef>

namespace pppp {
    Ruleset::~Ruleset() {}

    static const Ruleset* const RULESETS[] = {
        &shared::get_const_instance<RulesetId::OSU>(),
        &shared::get_const_instance<RulesetId::TAIKO>(),
        &shared::get_const_instance<RulesetId::FRUITS>(),
        &shared::get_const_instance<RulesetId::MANIA>(),
    };
    static const size_t RULESET_COUNT = sizeof(RULESETS) / sizeof(RULESETS[0]);

    const Ruleset& ruleset(RulesetId::Value id) {
        const size_t index = static_cast<size_t>(id);
        if (index >= RULESET_COUNT) return *RULESETS[RulesetId::OSU];

        return *RULESETS[index];
    }
} // namespace pppp

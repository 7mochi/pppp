#pragma once

#include "pppp/ruleset.h"

namespace pppp { namespace shared {
    template <RulesetId::Value Id>
    const Ruleset& get_const_instance();
}} // namespace pppp::shared

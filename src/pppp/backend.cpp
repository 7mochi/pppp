#include "pppp/backend.h"

#include "pppp/isa/math/engine.h"
#include "pppp/isa/parser/engine.h"

namespace pppp {
    EngineKind::Value parser_backend() { return isa::parser::get_active_implementation()->kind; }

    EngineKind::Value math_backend() { return isa::math::get_active_implementation()->kind; }
} // namespace pppp

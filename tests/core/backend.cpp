#include "pppp/backend.h"

#include "pppp/isa/implementation.h"
#include "pppp/isa/math/engine.h"
#include "pppp/isa/parser/engine.h"

#include <cstdlib>
#include <cstring>
#include <doctest.h>
#include <ostream> // IWYU pragma: keep

namespace pppp { namespace test {
    template <typename Impl>
    void check_backend(pppp::EngineKind::Value kind, const Impl& active,
                       const pppp::isa::AvailableImplementationList<Impl>& available) {
        CHECK(kind == active.kind);
        CHECK(std::strcmp(pppp::isa::name(kind), active.name) == 0);

        const char* override = std::getenv("PPPP_ISA");
        if (override == 0 || !*override || std::strcmp(override, "auto") == 0) return;

        const Impl* requested = available[override];
        if (requested && requested->supported_by_runtime_system()) {
            CHECK(kind == requested->kind);
            CHECK(std::strcmp(active.name, override) == 0);
        } else {
            const Impl* best = available.detect_best_supported();
            CHECK(kind == best->kind);
        }
    }

    TEST_CASE("backend reports the selected engine") {
        const pppp::EngineKind::Value parser_kind = pppp::parser_backend();
        CHECK(pppp::parser_backend() == parser_kind);
        pppp::test::check_backend(parser_kind, *pppp::isa::parser::get_active_implementation(),
                                  pppp::isa::parser::get_available_implementations());

        const pppp::EngineKind::Value math_kind = pppp::math_backend();
        CHECK(pppp::math_backend() == math_kind);
        pppp::test::check_backend(math_kind, *pppp::isa::math::get_active_implementation(),
                                  pppp::isa::math::get_available_implementations());
    }
}} // namespace pppp::test

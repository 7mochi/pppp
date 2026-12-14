-- xmake build for pp++ | osu! difficulty and performance calculation for all four gamemodes in C++98.
--
-- Quick start:
--   just build                 # build (debug, auto ISA)
--   just test                  # build and run the C++98 and C API tests
--   just build release avx512  # release build limited to AVX-512 and below
--
-- ISA ceilings: auto, scalar, sse2, ssse3, avx, avx2, avx512, neon.
-- Modes: debug, releasedbg, minsizerel, release.
-- Bindings: just test-python, just test-csharp.

includes("version.lua")

set_project("pp++")
set_version(pppp_version)
add_defines("PPPP_VERSION=\"" .. pppp_version .. "\"")

-- Set language standard
set_languages("c++98")

add_rules("mode.release", "mode.releasedbg", "mode.minsizerel", "mode.debug")

set_policy("build.sanitizer.address", false)
set_policy("build.sanitizer.memory", false)
set_policy("build.sanitizer.leak", false)
set_policy("build.sanitizer.undefined", false)

set_policy("build.optimization.lto", is_mode("release") and not is_plat("mingw"))

-- Utils
includes("utils.lua")

-- Third-party packages
add_repositories("pppp-repo xmake")
add_requires("optional-lite v3.6.0", "variant-lite 2022.12.03", "span-lite 0.11.0",
             "string-view-lite v1.8.0")

-- Project options
for _, o in ipairs({
    {"pppp_warnings_as_errors", false,  "Treat compiler warnings as errors"},
    {"pppp_legacy_windows",     false,  "Use a legacy-compatible MSVCRT MinGW toolchain (experimental)"},
    {"pppp_x86_baseline",       "sse2", "32-bit x86 floating-point baseline (x87 is experimental)", {"sse2", "x87"}},
    {"pppp_isa",                "auto", "Set the ISA engine ceiling: auto, scalar, sse2, ssse3, avx, avx2, avx512 or neon", {"auto", "scalar", "sse2", "ssse3", "avx", "avx2", "avx512", "neon"}},
    {"pppp_x86_avx2",           false,  "Build the AVX2 engine for 32-bit x86" },
}) do
    option(o[1])
        set_default(o[2])
        set_showmenu(true)
        set_description(o[3])
        if o[4] then
            set_values(table.unpack(o[4]))
        end
    option_end()
end

-- Flags
includes("xmake/global_flags.lua")
includes("xmake/compile_flags.lua")

global_flags()

-- Platform configs
if is_plat("macosx") and os.getenv("IN_NIX_SHELL") then
    -- The Nix devShell's default compiler cannot link against the macOS SDK.
    -- Release builds outside Nix use xmake's default Apple clang, which applies
    -- the per-file ISA flags.
    set_toolchains("xcode")
end

-- Submodules
includes("xmake/isa.lua")
includes("xmake/targets.lua")
includes("xmake/tests.lua")

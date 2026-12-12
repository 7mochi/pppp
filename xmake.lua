-- Set language standard
set_languages("c++98")

add_rules("mode.release")
add_rules("mode.releasedbg")
add_rules("mode.minsizerel")
add_rules("mode.debug")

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
option("pppp_warnings_as_errors")
    set_default(false)
    set_showmenu(true)
    set_description("Treat compiler warnings as errors")
option_end()
option("pppp_legacy_windows")
    set_default(false)
    set_showmenu(true)
    set_description("Use a legacy-compatible MSVCRT MinGW toolchain (experimental)")
option_end()
option("pppp_x86_baseline")
    set_default("sse2")
    set_values("sse2", "x87")
    set_showmenu(true)
    set_description("32-bit x86 floating-point baseline (x87 is experimental)")
option_end()
option("pppp_isa")
    set_default("auto")
    set_values("auto", "scalar", "sse2", "ssse3", "avx2", "neon")
    set_showmenu(true)
    set_description("Set the ISA engine ceiling for the parser and math kernels: auto, scalar, sse2, ssse3, avx2 or neon (scalar builds only the scalar engines)")
option_end()
option("pppp_x86_avx2")
    set_default(false)
    set_showmenu(true)
    set_description("Build the AVX2 engine for 32-bit x86")
option_end()

-- Define version
includes("version.lua")
add_defines("PPPP_VERSION=\"" .. pppp_version .. "\"")

-- Platform configs
if is_plat("macosx") then
    -- Use the system Xcode toolchain. xmake's default detection can pick a
    -- nix GCC that cannot link against the macOS SDK.
    set_toolchains("xcode")
end

if is_mode("release") and is_plat("linux") then
    -- Linux consumers that link with pkg-config don't use -flto. The static libraries include
    -- both regular and LTO objects.
    add_cxflags("-ffat-lto-objects")
end

if is_mode("debug") then
    -- The Nix cross stdenv defines _FORTIFY_SOURCE, which warns without -O.
    add_cxflags("-Wno-error=cpp")
end

if legacy_windows() then
    if x86_32() then
        add_defines("WINVER=0x0400", "_WIN32_WINNT=0x0400")
    else
        add_defines("WINVER=0x0502", "_WIN32_WINNT=0x0502")
    end
end

-- Submodules
includes("xmake/flags.lua")
includes("xmake/isa.lua")
includes("xmake/targets.lua")
includes("xmake/tests.lua")

-- Shared settings for the files under xmake/. The options are declared in xmake.lua and read here.
pppp = {
    with_fosu = get_config("pppp_with_fosu") ~= false,
    build_tests = get_config("pppp_build_tests") ~= false,
    warnings_as_errors = get_config("pppp_warnings_as_errors") == true,
    doctest_dir = get_config("doctest_dir") or "",
    cjson_dir = get_config("cjson_dir") or "",
    isa = get_config("pppp_isa") or "auto",
    x86_avx2 = get_config("pppp_x86_avx2") == true,
    x86_baseline = get_config("pppp_x86_baseline") or "sse2",
    legacy_windows = get_config("pppp_legacy_windows") == true,
    windows = is_plat("windows", "mingw"),
    x86_32 = is_arch("x86", "i386", "i486", "i586", "i686"),
}

if (pppp.isa == "sse2" or pppp.isa == "ssse3") and not (pppp.x86_32 or is_arch("x64", "x86_64")) then
    raise("SSE parser engines need an x86 target")
end

if pppp.isa == "avx2" and not (pppp.x86_32 or is_arch("x64", "x86_64")) then
    raise("isa=avx2 needs an x86 target")
end

if pppp.isa == "neon" and not is_arch("arm64", "aarch64") then
    raise("isa=neon needs an AArch64 target")
end

if pppp.legacy_windows then
    if not is_plat("mingw") or not (pppp.x86_32 or is_arch("x64", "x86_64")) then
        raise("legacy Windows requires an x86 or x64 MinGW toolchain built for the target OS")
    end
    if pppp.build_tests then
        raise("configure the experimental legacy DLL with --pppp_build_tests=n")
    end
end

pppp.engine_suffix = pppp.windows and ".dll" or is_plat("macosx") and ".dylib" or ".so"
-- Keep 32-bit AVX2 opt-in; SSSE3 was faster in the starter-map benchmark.
pppp.x86_engine = (pppp.isa == "auto" or pppp.isa == "avx2") and
                  (is_arch("x64", "x86_64") or (pppp.x86_32 and (pppp.x86_avx2 or pppp.isa == "avx2")))
pppp.sse2_engine = (pppp.isa == "auto" or pppp.isa == "sse2") and (pppp.x86_32 or is_arch("x64", "x86_64"))
pppp.ssse3_engine = (pppp.isa == "auto" or pppp.isa == "ssse3") and (pppp.x86_32 or is_arch("x64", "x86_64"))
pppp.arm_engine = (pppp.isa == "auto" or pppp.isa == "neon") and is_arch("arm64", "aarch64")

function pppp.as_list(value)
    if type(value) == "table" then
        return value
    end
    return { value }
end

-- Join paths with the project root because included files run from their own directory.
function pppp.path(rel)
    return path.join(os.projectdir(), rel)
end

if pppp.build_tests and pppp.doctest_dir == "" then
    add_requires("pppp-doctest")
end

if pppp.build_tests and pppp.with_fosu and pppp.cjson_dir == "" then
    -- cJSON is only for the tests. Build it without LTO because the release test binaries cannot
    -- link the LTO version.
    add_requires("pppp-cjson", { configs = { lto = false } })
end

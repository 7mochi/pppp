-- Each target is defined after the targets it depends on. Wildcards pick up new source files.
target("pppp_options")
    set_kind("headeronly")

    add_includedirs(pppp.path("include"), { public = true })
    add_sysincludedirs(pppp.path("third_party/optional-bare/include"), pppp.path("third_party/variant-lite/include"), { public = true })
    add_headerfiles(pppp.path("include/(pppp/**.h)"))
    -- capi.h is installed with pppp_c. version.h stays here because config.h includes it.
    remove_headerfiles(pppp.path("include/pppp/capi.h"))
target_end()

-- pppp_c is a shared library and can load at any address. The static libraries it links must also
-- work at any address.
local function pppp_pic()
    if not pppp.windows then
        add_cxflags("-fPIC")
    end
end

local function pppp_library(name, basename, files, deps, extra)
    target(name)
        set_kind("static")
        set_basename(basename)

        add_includedirs(pppp.path("src"))
        pppp_pic()

        for _, file in ipairs(pppp.as_list(files)) do
            add_files(pppp.path(file))
        end

        add_deps("pppp_options")

        pppp_library_flags()

        for _, dep in ipairs(pppp.as_list(deps)) do
            add_deps(dep)
        end

        if extra then
            extra()
        end
    target_end()
end

target("utils")
    set_kind("static")
    set_basename("pppp_utils")

    add_includedirs(pppp.path("src"))
    pppp_pic()
    if pppp.x86_32 then
        add_files(pppp.path("src/pppp/utils/**.cpp"), {force = {cxflags = pppp_x86_baseline_flags()}})
    else
        add_files(pppp.path("src/pppp/utils/**.cpp"))
    end
    add_sysincludedirs(pppp.path("third_party/fosu/src"))
    -- Keep SIMD code out of the baseline object, including during LTO.
    if pppp.isa ~= "scalar" and (pppp.x86_32 or is_arch("x64", "x86_64")) then
        add_defines("PPPP_MATH_SSE2", "PPPP_MATH_AVX")
        if is_plat("windows") then
            local sse2 = pppp.x86_32 and {"/arch:SSE2", "/GL-"} or {"/GL-"}
            add_files(pppp.path("src/pppp/simd/logistic_sum_sse2.cpp"), pppp.path("src/pppp/simd/harmonic_sum_sse2.cpp"), {force = {cxflags = sse2}})
            add_files(pppp.path("src/pppp/simd/logistic_sum_avx.cpp"), pppp.path("src/pppp/simd/harmonic_sum_avx.cpp"), {force = {cxflags = {"/arch:AVX", "/GL-"}}})
        else
            local sse2 = {"-msse2", "-mno-avx", "-fno-lto"}
            local avx = {"-mavx", "-mno-avx2", "-mno-fma", "-fno-lto"}
            if pppp.x86_32 then
                for _, flags in ipairs({sse2, avx}) do
                    table.insert(flags, 1, "-march=i586")
                    table.insert(flags, "-mfpmath=sse")
                    table.insert(flags, "-mstackrealign")
                end
            end
            add_files(pppp.path("src/pppp/simd/logistic_sum_sse2.cpp"), pppp.path("src/pppp/simd/harmonic_sum_sse2.cpp"), {force = {cxflags = sse2}})
            add_files(pppp.path("src/pppp/simd/logistic_sum_avx.cpp"), pppp.path("src/pppp/simd/harmonic_sum_avx.cpp"), {force = {cxflags = avx}})
        end
    end
    if pppp.isa ~= "scalar" and is_arch("x64", "x86_64") then
        add_defines("PPPP_MATH_AVX512")
        if is_plat("windows") then
            add_files(pppp.path("src/pppp/simd/logistic_sum_avx512.cpp"), {force = {cxflags = {"/arch:AVX512", "/GL-"}}})
        else
            add_files(pppp.path("src/pppp/simd/logistic_sum_avx512.cpp"), {force = {cxflags = {"-mavx512f", "-mno-fma", "-fno-lto"}}})
        end
    end

    add_deps("pppp_options")

    pppp_library_flags(nil, true)

    after_install(function (target)
        local dir = path.join(target:installdir(), "include", "nonstd")
        os.mkdir(dir)
        os.cp(path.join(os.projectdir(), "third_party/optional-bare/include/nonstd/*.hpp"), dir)
        os.cp(path.join(os.projectdir(), "third_party/variant-lite/include/nonstd/*.hpp"), dir)
        os.cp(path.join(os.projectdir(), "third_party/optional-bare/LICENSE.txt"), path.join(dir, "optional-bare-LICENSE.txt"))
        os.cp(path.join(os.projectdir(), "third_party/variant-lite/LICENSE.txt"), path.join(dir, "variant-lite-LICENSE.txt"))
    end)
target_end()

pppp_library("beatmaps", "pppp_beatmaps", "src/pppp/beatmaps/**.cpp", "utils")
pppp_library("mods", "pppp_mods", "src/pppp/mods/**.cpp", "utils")
pppp_library("common", "pppp_common", "src/pppp/common/**.cpp", {"utils", "mods"})

-- osu!catch
pppp_library("catch_base", "pppp_catch_base",
    {"src/pppp/fruits/*.cpp", "src/pppp/fruits/mods/*.cpp", "src/pppp/fruits/object/*.cpp"},
    {"utils", "beatmaps", "common", "mods"})

pppp_library("catch_difficulty", "pppp_catch_difficulty",
    "src/pppp/fruits/difficulty/**.cpp", {"catch_base", "common"},
    function() remove_files(pppp.path("src/pppp/fruits/difficulty/catch_performance_*.cpp")) end)

pppp_library("catch_performance", "pppp_catch_performance",
    "src/pppp/fruits/difficulty/catch_performance_*.cpp", "catch_difficulty")

target("catch")
    set_kind("headeronly")
    add_deps("catch_performance")
target_end()

-- osu!mania
pppp_library("mania_base", "pppp_mania_base",
    {"src/pppp/mania/*.cpp", "src/pppp/mania/mods/*.cpp", "src/pppp/mania/patterns/*.cpp"},
    {"utils", "beatmaps", "common", "mods"})

pppp_library("mania_difficulty", "pppp_mania_difficulty",
    "src/pppp/mania/difficulty/**.cpp", {"mania_base", "common"},
    function() remove_files(pppp.path("src/pppp/mania/difficulty/mania_performance_*.cpp")) end)

pppp_library("mania_performance", "pppp_mania_performance",
    "src/pppp/mania/difficulty/mania_performance_*.cpp", "mania_difficulty")

target("mania")
    set_kind("headeronly")
    add_deps("mania_performance")
target_end()

-- osu!standard
pppp_library("osu_base", "pppp_osu_base",
    {"src/pppp/osu/*.cpp", "src/pppp/osu/mods/*.cpp", "src/pppp/osu/object/*.cpp"},
    {"utils", "beatmaps", "common", "mods"})

pppp_library("osu_difficulty", "pppp_osu_difficulty",
    "src/pppp/osu/difficulty/**.cpp", {"osu_base", "common"},
    function()
        remove_files(pppp.path("src/pppp/osu/difficulty/osu_performance_*.cpp"),
                     pppp.path("src/pppp/osu/difficulty/osu_legacy_score_miss_calculator.cpp"))
    end)

pppp_library("osu_performance", "pppp_osu_performance",
    "src/pppp/osu/difficulty/osu_performance_*.cpp", "osu_difficulty",
    function() add_files(pppp.path("src/pppp/osu/difficulty/osu_legacy_score_miss_calculator.cpp")) end)

target("osu")
    set_kind("headeronly")
    add_deps("osu_performance")
target_end()

-- osu!taiko
pppp_library("taiko_base", "pppp_taiko_base",
    {"src/pppp/taiko/*.cpp", "src/pppp/taiko/mods/*.cpp"},
    {"utils", "beatmaps", "common", "mods"})

pppp_library("taiko_difficulty", "pppp_taiko_difficulty",
    "src/pppp/taiko/difficulty/**.cpp", {"taiko_base", "common"},
    function() remove_files(pppp.path("src/pppp/taiko/difficulty/taiko_performance_*.cpp")) end)

pppp_library("taiko_performance", "pppp_taiko_performance",
    "src/pppp/taiko/difficulty/taiko_performance_*.cpp", "taiko_difficulty")

target("taiko")
    set_kind("headeronly")
    add_deps("taiko_performance")
target_end()

pppp_library("api", "pppp_api",
    {"src/pppp/difficulty.cpp", "src/pppp/performance.cpp"},
    {"catch", "mania", "osu", "taiko"},
    function() pppp_install_pkgconfig("pppp") end)

target("pppp")
    set_kind("headeronly")
    add_deps("api")
target_end()

target("pppp_internal")
    set_kind("headeronly")
    set_default(false)

    add_includedirs(pppp.path("src"), { public = true })
target_end()

if pppp.with_fosu then
target("fosu_parser")
    set_kind("static")
    set_basename("fosu")

    pppp_pic()
    add_files(
        pppp.path("third_party/fosu/src/fosu/engine/parsing/decimal.cpp"),
        pppp.path("third_party/fosu/src/fosu/engine/parsing/lookup_tables.cpp"),
        pppp.path("third_party/fosu/src/fosu/engine/parse_document.cpp"),
        pppp.path("third_party/fosu/src/fosu/engine/runtime/loader.cc"),
        pppp.path("third_party/fosu/src/fosu/runtime.cc"))
    add_includedirs(pppp.path("third_party/fosu/src"), { public = true })
    add_sysincludedirs(pppp.path("third_party/optional-bare/include"), pppp.path("third_party/span-lite/include"),
                       pppp.path("third_party/string-view-lite/include"), pppp.path("third_party/atomic-lite/include"),
                       { public = true })
    add_defines('FOSU_DEFAULT_BACKEND="auto"', 'FOSU_ENGINE_SUFFIX="' .. pppp.engine_suffix .. '"',
                "FOSU_BUILDING_RUNTIME", "FOSU_DISABLE_SIMD")

    if not is_plat("windows") and is_arch("x64", "x86_64") then
        add_cxflags("-march=x86-64")
    end

    if pppp.sse2_engine or pppp.ssse3_engine then
        add_defines("FOSU_HAS_SSE2")
    end
    if pppp.ssse3_engine then add_defines("FOSU_HAS_SSSE3") end
    if pppp.x86_engine then
        add_defines("FOSU_HAS_AVX2")
    elseif pppp.arm_engine then
        add_defines("FOSU_HAS_NEON")
    end

    pppp_library_flags(true)

    if is_plat("linux") then
        add_syslinks("dl")
    end

    add_headerfiles(pppp.path("third_party/fosu/src/(fosu/**.h)"))

    after_install(function (target)
        local dir = path.join(target:installdir(), "include", "nonstd")
        os.mkdir(dir)
        os.cp(path.join(os.projectdir(), "third_party/span-lite/include/nonstd/*.hpp"), dir)
        os.cp(path.join(os.projectdir(), "third_party/string-view-lite/include/nonstd/*.hpp"), dir)
        os.cp(path.join(os.projectdir(), "third_party/atomic-lite/include/nonstd/*.hpp"), dir)
        os.cp(path.join(os.projectdir(), "third_party/span-lite/LICENSE.txt"), path.join(dir, "span-lite-LICENSE.txt"))
        os.cp(path.join(os.projectdir(), "third_party/string-view-lite/LICENSE.txt"), path.join(dir, "string-view-lite-LICENSE.txt"))
        os.cp(path.join(os.projectdir(), "third_party/atomic-lite/LICENSE.txt"), path.join(dir, "atomic-lite-LICENSE.txt"))
    end)
target_end()

local function fosu_engine(variant, defines, flags)
    target("fosu_engine_" .. variant)
        set_kind("shared")
        if variant == "sse2" or variant == "ssse3" or (pppp.x86_32 and variant == "avx2") then
            set_policy("build.optimization.lto", false)
        end
        if is_plat("mingw") then
            set_filename("fosu_engine_" .. variant .. ".dll")
        end
        pppp_legacy_dll_flags()

        add_files(
            pppp.path("third_party/fosu/src/fosu/engine/runtime/entry.cc"),
            pppp.path("third_party/fosu/src/fosu/engine/parse_document.cpp"),
            pppp.path("third_party/fosu/src/fosu/engine/parsing/decimal.cpp"),
            pppp.path("third_party/fosu/src/fosu/engine/parsing/lookup_tables.cpp"))
        add_includedirs(pppp.path("third_party/fosu/src"))
        add_sysincludedirs(pppp.path("third_party/optional-bare/include"), pppp.path("third_party/span-lite/include"),
                           pppp.path("third_party/string-view-lite/include"), pppp.path("third_party/atomic-lite/include"))
        add_defines(table.unpack(defines))

        if is_plat("windows") then
            if variant == "avx2" then
                add_cxflags("/arch:AVX2", {force = true})
            elseif pppp.x86_32 and (variant == "sse2" or variant == "ssse3") then
                add_cxflags("/arch:SSE2", {force = true})
            end
        else
            if variant == "sse2" or variant == "ssse3" then
                add_cxflags(pppp.x86_32 and "-march=i686" or "-march=x86-64", {force = true})
            end
            if pppp.x86_32 and variant == "avx2" then
                add_cxflags("-mfpmath=sse", "-mstackrealign", "-fno-lto", {force = true})
            end
            add_cxflags(table.unpack(flags))
            add_ldflags("-Wl,--exclude-libs,ALL")
        end

        pppp_library_flags(true, variant == "sse2" or variant == "ssse3" or (pppp.x86_32 and variant == "avx2"))
    target_end()
end

if pppp.sse2_engine then
    fosu_engine("sse2", {"FOSU_COMPILE_SSE2"}, {"-msse2", "-mfpmath=sse", "-mno-avx", "-fvisibility=hidden"})
end
if pppp.ssse3_engine then
    fosu_engine("ssse3", {"FOSU_COMPILE_SSSE3"}, {"-mssse3", "-mfpmath=sse", "-mno-avx", "-fvisibility=hidden"})
end

if pppp.x86_engine then
    local avx2_flags = pppp.x86_32 and
                       {"-march=i686", "-mavx2", "-mbmi", "-mbmi2", "-mlzcnt", "-mpopcnt", "-fvisibility=hidden"} or
                       {"-march=x86-64-v3", "-fno-plt", "-fvisibility=hidden"}
    fosu_engine("avx2", {"FOSU_COMPILE_AVX2", "FOSU_HAS_AVX2"}, avx2_flags)
elseif pppp.arm_engine then
    fosu_engine("neon", {"FOSU_HAS_NEON"}, {"-fvisibility=hidden"})
end

target("fosu")
    set_kind("static")
    set_basename("pppp_fosu")

    add_includedirs(pppp.path("src"))
    pppp_pic()
    add_files(pppp.path("src/pppp/fosu/beatmap.cpp"), pppp.path("src/pppp/fosu/backend.cpp"))

    add_deps("pppp", "fosu_parser")

    pppp_library_flags(true)

    if pppp.sse2_engine then add_deps("fosu_engine_sse2", {links = false}) end
    if pppp.ssse3_engine then add_deps("fosu_engine_ssse3", {links = false}) end
    if pppp.x86_engine then
        -- Build and install the engine, but don't link it into the static `fosu` library. At run
        -- time, the loader finds it next to the library or program that uses it.
        add_deps("fosu_engine_avx2", {links = false})
    elseif pppp.arm_engine then
        add_deps("fosu_engine_neon", {links = false})
    end

    if is_plat("linux") then
        add_syslinks("dl")
    end

    pppp_install_pkgconfig("pppp_fosu")
target_end()

target("pppp_c")
    set_kind("shared")
    set_basename("pppp_c")
    if is_plat("mingw") then
        set_filename("pppp_c.dll")
    end
    pppp_legacy_dll_flags()

    add_includedirs(pppp.path("src"))
    add_files(pppp.path("src/pppp/capi.cpp"))
    add_deps("pppp", "fosu")
    -- Don't link the engine into the shared library because the loader opens it at run time.
    if pppp.sse2_engine then add_deps("fosu_engine_sse2", {links = false}) end
    if pppp.ssse3_engine then add_deps("fosu_engine_ssse3", {links = false}) end
    if pppp.x86_engine then
        add_deps("fosu_engine_avx2", {links = false})
    elseif pppp.arm_engine then
        add_deps("fosu_engine_neon", {links = false})
    end
    add_defines("PPPP_C_BUILD")
    add_headerfiles(pppp.path("include/(pppp/capi.h)"), pppp.path("include/(pppp/version.h)"))

    pppp_library_flags()

    if not pppp.windows then
        add_cxflags("-fvisibility=hidden")
    end

    if is_plat("linux") then
        -- Shared targets ignore add_ldflags and take link flags from shflags.
        add_shflags("-Wl,--version-script=" .. pppp.path("capi.map"))
        add_syslinks("dl")
    elseif is_plat("macosx") then
        -- macOS uses an exported symbols list instead of an ELF version script.
        add_shflags("-Wl,-exported_symbols_list," .. pppp.path("capi.exports"))
    end

    pppp_install_pkgconfig("pppp_c", false)

    -- The parser loader looks for `fosu_engine_*` beside the library that uses it. Keep the
    -- engine next to `libpppp_c.so` in the build tree and in the install lib directory.
    after_build(function (target)
        import("core.project.project")
        for _, variant in ipairs({"avx2", "neon", "sse2", "ssse3"}) do
            local engine = project.target("fosu_engine_" .. variant)
            if engine then
                -- Copying a file onto itself would truncate it. Skip the copy when the directories
                -- match.
                local source = engine:targetfile()
                local destdir = target:targetdir()
                if path.absolute(path.directory(source)) ~= path.absolute(destdir) then
                    os.cp(source, destdir)
                end
            end
        end
    end)

    after_install(function (target)
        import("core.project.project")
        for _, variant in ipairs({"avx2", "neon", "sse2", "ssse3"}) do
            local engine = project.target("fosu_engine_" .. variant)
            if engine then
                local source = engine:targetfile()
                local destdir = path.join(target:installdir(), "lib")
                if path.absolute(path.directory(source)) ~= path.absolute(destdir) then
                    os.cp(source, destdir)
                end
            end
        end
    end)
target_end()

end

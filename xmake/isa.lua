local flags = {
    scalar = {gcc = {}, msvc = {}},
    sse2 = {gcc = {"-msse2", "-mno-avx", "-fno-lto"}, msvc = {"/arch:SSE2", "/GL-"}},
    ssse3 = {gcc = {"-mssse3", "-mno-avx", "-fno-lto"}, msvc = {"/arch:SSE2", "/GL-"}},
    avx = {gcc = {"-mavx", "-mno-avx2", "-mno-fma", "-fno-lto"}, msvc = {"/arch:AVX", "/GL-"}},
    avx2 = {gcc = {"-mavx2", "-mno-fma", "-mbmi", "-mbmi2", "-mlzcnt", "-mpopcnt", "-fno-lto"},
            msvc = {"/arch:AVX2", "/GL-"}},
    avx512 = {gcc = {"-mavx512f", "-mno-fma", "-fno-lto"}, msvc = {"/arch:AVX512", "/GL-"}},
    neon = {gcc = {}, msvc = {}},
}

local ceilings = {
    scalar = {"scalar"},
    sse2 = {"scalar", "sse2"},
    ssse3 = {"scalar", "sse2", "ssse3"},
    avx2 = {"scalar", "sse2", "ssse3", "avx", "avx2"},
    neon = {"scalar", "neon"},
    auto = {"scalar", "sse2", "ssse3", "avx", "avx2", "avx512", "neon"},
}

-- Engine sources and flags for each level.
local engines = {
    {component = "MATH", level = "scalar", file = "src/pppp/isa/math/engine_scalar.cpp"},
    {component = "MATH", level = "sse2", file = "src/pppp/isa/math/engine_sse2.cpp"},
    {component = "MATH", level = "ssse3", file = "src/pppp/isa/math/engine_ssse3.cpp"},
    {component = "MATH", level = "avx", file = "src/pppp/isa/math/engine_avx.cpp"},
    {component = "MATH", level = "avx512", file = "src/pppp/isa/math/engine_avx512.cpp"},
    {component = "MATH", level = "neon", file = "src/pppp/isa/math/engine_neon.cpp"},
    {component = "PARSER", level = "scalar", file = "src/pppp/isa/parser/engine_scalar.cpp"},
    {component = "PARSER", level = "sse2", file = "src/pppp/isa/parser/engine_sse2.cpp"},
    {component = "PARSER", level = "ssse3", file = "src/pppp/isa/parser/engine_ssse3.cpp"},
    {component = "PARSER", level = "avx2", file = "src/pppp/isa/parser/engine_avx2.cpp"},
    {component = "PARSER", level = "neon", file = "src/pppp/isa/parser/engine_neon.cpp"},
}

-- Sources excluded from the library glob.
-- isa_check verifies that each one is registered.
local excluded = {
    "src/pppp/isa/math/engine_*.cpp",
    "src/pppp/isa/parser/engine_*.cpp",
}

local files = {}

local function level_supported(level)
    if level == "scalar" then
        return true
    elseif level == "neon" then
        return is_arch("arm64", "aarch64")
    elseif level == "avx512" then
        return is_arch("x64", "x86_64")
    end
    return is_arch("x86", "i386", "i486", "i586", "i686", "x64", "x86_64")
end

local function level_enabled(level)
    local isa = get_config("pppp_isa") or "auto"
    if not table.contains(ceilings[isa] or ceilings.auto, level) then
        return false
    end
    if not level_supported(level) then
        return false
    end
    if level == "avx2" and x86_32() then
        return get_config("pppp_x86_avx2") == true or isa == "avx2"
    end
    return true
end

local function level_flags(level)
    local result = {}
    local selected = flags[level]
    local list = is_plat("windows") and selected.msvc or selected.gcc
    for _, flag in ipairs(list) do
        table.insert(result, flag)
    end
    if x86_32() and level ~= "scalar" and not is_plat("windows") then
        table.insert(result, 1, level == "avx2" and "-march=i686" or "-march=i586")
        table.insert(result, "-mfpmath=sse")
        table.insert(result, "-mstackrealign")
    end
    return result
end

function add_isa_engines()
    for _, engine in ipairs(engines) do
        files[engine.file] = true
        if level_enabled(engine.level) then
            add_defines("PPPP_" .. engine.component .. "_" .. string.upper(engine.level))
            add_files(path.join(os.projectdir(), engine.file), {force = {cxflags = level_flags(engine.level)}})
        end
    end
end

function add_isa_defines()
    for _, engine in ipairs(engines) do
        if level_enabled(engine.level) then
            add_defines("PPPP_" .. engine.component .. "_" .. string.upper(engine.level))
        end
    end
end

function isa_check()
    local isa = get_config("pppp_isa") or "auto"
    if (isa == "sse2" or isa == "ssse3" or isa == "avx2") and
       not is_arch("x86", "i386", "i486", "i586", "i686", "x64", "x86_64") then
        return "--pppp_isa=" .. isa .. " needs an x86 target"
    end
    if isa == "neon" and not is_arch("arm64", "aarch64") then
        return "--pppp_isa=neon needs an AArch64 target"
    end
    for _, pattern in ipairs(excluded) do
        for _, file in ipairs(os.files(path.join(os.projectdir(), pattern))) do
            local relative = path.relative(file, os.projectdir()):gsub("\\", "/")
            if not files[relative] then
                return relative .. " is not added through the ISA helper"
            end
        end
    end
end

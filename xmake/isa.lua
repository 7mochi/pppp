local levels = {"scalar", "sse2", "ssse3", "avx", "avx2", "avx512"}

local ceilings = {}
for i, level in ipairs(levels) do
    ceilings[level] = {}
    for j = 1, i do
        table.insert(ceilings[level], levels[j])
    end
end
ceilings.neon = {"scalar", "neon"}
ceilings.auto = {}
for _, level in ipairs(levels) do
    table.insert(ceilings.auto, level)
end
table.insert(ceilings.auto, "neon")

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

function isa_level_enabled(level)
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

function isa_check()
    local isa = get_config("pppp_isa") or "auto"
    if (isa == "sse2" or isa == "ssse3" or isa == "avx" or isa == "avx2") and
       not is_arch("x86", "i386", "i486", "i586", "i686", "x64", "x86_64") then
        return "--pppp_isa=" .. isa .. " needs an x86 target"
    end

    if isa == "avx512" and not is_arch("x64", "x86_64") then
        return "--pppp_isa=avx512 needs an x86-64 target"
    end

    if isa == "neon" and not is_arch("arm64", "aarch64") then
        return "--pppp_isa=neon needs an AArch64 target"
    end
end

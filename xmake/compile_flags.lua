local isa_flags_table = {
    scalar = {gcc = {}, msvc = {}},
    sse2 = {gcc = {"-msse2", "-mno-avx", "-fno-lto"}, msvc = {"/arch:SSE2", "/GL-"}},
    ssse3 = {gcc = {"-mssse3", "-mno-avx", "-fno-lto"}, msvc = {"/arch:SSE2", "/GL-"}},
    avx = {gcc = {"-mavx", "-mno-avx2", "-mno-fma", "-fno-lto"}, msvc = {"/arch:AVX", "/GL-"}},
    avx2 = {gcc = {"-mavx2", "-mno-fma", "-mbmi", "-mbmi2", "-mlzcnt", "-mpopcnt", "-fno-lto"},
            msvc = {"/arch:AVX2", "/GL-"}},
    avx512 = {gcc = {"-mavx512f", "-mavx512cd", "-mavx512vl", "-mavx512bw", "-mavx512dq",
                     "-mavx2", "-mfma", "-mbmi", "-mbmi2", "-mlzcnt", "-mf16c", "-mmovbe", "-fno-lto"},
              msvc = {"/arch:AVX512", "/GL-"}},
    neon = {gcc = {}, msvc = {}},
}

function floating_point_flags()
    if is_plat("windows") then
        add_cxflags("/fp:precise")
    else
        add_cxflags("-ffp-contract=off")
        add_cxflags("-fno-math-errno")
    end
end

function x86_baseline_flags()
    if not x86_32() then
        return
    end

    local x87 = (get_config("pppp_x86_baseline") or "sse2") == "x87"
    if is_plat("windows") then
        add_cxflags(x87 and "/arch:IA32" or "/arch:SSE2")
    elseif x87 then
        add_cxflags("-march=i586", "-mno-mmx", "-mno-sse", "-mno-sse2", "-mfpmath=387", {force = true})
    else
        add_cxflags("-msse2", "-mfpmath=sse", {force = true})
    end
end

function isa_flags(level)
    local result = {}
    local selected = isa_flags_table[level]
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

function warning_flags()
    if get_config("pppp_warnings_as_errors") ~= true then
        return
    end

    set_warnings("error")
    add_cxflags("-Wall", "-Wextra", "-pedantic")
    -- Stub bodies leave parameters, helpers and globals unused.
    add_cxflags("-Wno-unused")
end

function compile_flags()
    add_cxflags("-fno-exceptions", "-fno-rtti")
    if not is_plat("windows", "mingw") then
        add_cxflags("-fPIC")
    end

    if is_mode("release") and is_plat("linux") then
        -- Linux consumers that link with pkg-config don't use -flto. The static
        -- library includes both regular and LTO objects.
        add_cxflags("-ffat-lto-objects")
    end

    floating_point_flags()
    x86_baseline_flags()
    warning_flags()
end

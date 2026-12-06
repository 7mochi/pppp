-- Each target gets its own flags. The library turns exceptions off, but doctest needs them.

-- fosu has some warnings we leave alone. Add these flags only to targets that include fosu, and
-- only for the compiler that needs them.
local function pppp_compiler_suppressions(parser)
    on_config(function (target)
        local compiler = target:compiler("cxx")
        local name = compiler and compiler:name() or ""
        if name:match("clang") then
            if parser then
                -- Clang warns about unnamed template arguments and about memcpy on a C++ class.
                target:add("cxflags", "-Wno-unnamed-type-template-args", "-Wno-nontrivial-memcall")
            end
        elseif parser and (name:match("gcc") or name:match("gxx") or name:match("mingw")) then
            -- GCC warns about a value that may be uninitialized and about memcpy on a C++ class.
            target:add("cxflags", "-Wno-maybe-uninitialized", "-Wno-class-memaccess")
        end
    end)
end

-- Keep SSE2 as the default for reproducible x86 results. The optional x87 baseline
-- enables testing on pre-SSE2 processors without changing other architectures.
function pppp_x86_baseline_flags()
    if not pppp.x86_32 then
        return {}
    end
    if is_plat("windows") then
        if pppp.x86_baseline == "x87" then
            return {"/arch:IA32"}
        else
            return {"/arch:SSE2"}
        end
    elseif pppp.x86_baseline == "x87" then
        return {"-march=i586", "-mno-mmx", "-mno-sse", "-mno-sse2", "-mfpmath=387"}
    else
        return {"-msse2", "-mfpmath=sse"}
    end
end

local function pppp_x86_flags()
    local flags = pppp_x86_baseline_flags()
    if #flags > 0 then
        add_cxflags(flags, {force = pppp.x86_baseline == "x87"})
    end
end

function pppp_library_flags(parser, engine_baseline)
    if not engine_baseline then pppp_x86_flags() end
    if pppp.legacy_windows then
        local version = pppp.x86_32 and "0x0400" or "0x0502"
        add_defines("WINVER=" .. version, "_WIN32_WINNT=" .. version)
    end
    set_warnings("allextra", "pedantic")

    if pppp.warnings_as_errors then
        set_warnings("error")
    end

    pppp_compiler_suppressions(parser)

    if is_plat("windows") then
        -- Match the other compilers. Use precise floating point, and turn off exceptions and RTTI.
        add_cxflags("/fp:precise", "/GR-", "/EHs-c-")
    else
        -- The 64-bit code uses long long, which C++98 rejects.
        add_cxflags("-Wshadow", "-Wundef", "-Wcast-align", "-Wno-long-long")
        -- Turn off fused multiply-add because it changes the results.
        add_cxflags("-ffp-contract=off")
        -- The math functions stop setting errno. The results are the same.
        add_cxflags("-fno-math-errno")

        -- Turn off exceptions and RTTI. Sections for each function and data item let the linker
        -- drop unused code.
        add_cxflags("-fno-exceptions", "-fno-rtti", "-ffunction-sections", "-fdata-sections")

        if is_plat("macosx") then
            add_ldflags("-Wl,-dead_strip")
        else
            add_ldflags("-Wl,--gc-sections")
        end
    end
end

-- These flags set the PE header and keep the GCC/C++ runtime inside the DLL.
-- The selected toolchain must itself use MSVCRT and support the target OS/CPU.
function pppp_legacy_dll_flags()
    if pppp.legacy_windows then
        local major = pppp.x86_32 and "4" or "5"
        local minor = pppp.x86_32 and "0" or "2"
        add_shflags("-static", "-static-libgcc", "-static-libstdc++",
                    "-Wl,--subsystem,windows:" .. major .. "." .. minor,
                    "-Wl,--major-os-version," .. major, "-Wl,--minor-os-version," .. minor, {force = true})
    end
end

function pppp_test_flags(parser)
    pppp_x86_flags()
    set_warnings("allextra", "pedantic")

    if pppp.warnings_as_errors then
        set_warnings("error")
    end

    pppp_compiler_suppressions(parser)

    if not is_plat("windows") then
        -- The library's warning and floating-point flags, but exceptions stay on.
        add_cxflags("-Wshadow", "-Wundef", "-Wcast-align", "-Wno-long-long")
        add_cxflags("-ffp-contract=off", "-fno-math-errno")
    end
end

function pppp_parser_test_flags()
    pppp_x86_flags()
    set_warnings("allextra", "pedantic")

    if pppp.warnings_as_errors then
        set_warnings("error")
    end

    pppp_compiler_suppressions(true)

    if is_plat("macosx") then
        -- macOS deprecates sprintf; fosu's tests still use it.
        -- https://github.com/apple-oss-distributions/Libc/blob/main/include/_stdio.h#L311-L313
        add_cxflags("-Wno-deprecated-declarations")
    end

    if not is_plat("windows") then
        add_cxflags("-ffp-contract=off", "-fno-math-errno")
    end
end

function pppp_doctest_flags()
    if pppp.doctest_dir ~= "" then
        add_sysincludedirs(pppp.doctest_dir, { public = true })
    else
        add_packages("pppp-doctest")
    end

    add_defines("DOCTEST_CONFIG_NO_POSIX_SIGNALS")
end

function pppp_cjson_flags()
    if pppp.cjson_dir ~= "" then
        add_sysincludedirs(pppp.cjson_dir, { public = true })
    else
        add_packages("pppp-cjson")
    end
end

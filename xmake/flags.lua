function fp_flags()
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
    fp_flags()
    x86_baseline_flags()
    warning_flags()
end

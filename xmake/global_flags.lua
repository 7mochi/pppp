function global_flags()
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
end

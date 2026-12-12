function legacy_windows()
    return get_config("pppp_legacy_windows") == true
end

function x86_32()
    return is_arch("x86", "i386", "i486", "i586", "i686")
end

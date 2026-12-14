local check_isa = isa_check

target("pppp")
set_kind("static")

local files = "src/pppp/**.cpp|isa/math/engine_*.cpp|isa/parser/engine_*.cpp"
add_files(path.join(os.projectdir(), files))

add_includedirs(path.join(os.projectdir(), "include"))
add_includedirs(path.join(os.projectdir(), "src"))
add_packages("optional-lite", "variant-lite", "span-lite", "string-view-lite")
add_headerfiles(path.join(os.projectdir(), "include/pppp/**.h"))

compile_flags()
add_isa_engines()
if not is_plat("windows", "mingw") then
    add_cxflags("-fPIC")
end

target("pppp_c")
set_kind("shared")
set_basename("pppp_c")
if is_plat("mingw") then
    set_filename("pppp_c.dll")
end
add_files(path.join(os.projectdir(), "src/pppp/capi.cpp"))
add_includedirs(path.join(os.projectdir(), "include"))
add_includedirs(path.join(os.projectdir(), "src"))
add_packages("optional-lite", "variant-lite", "span-lite", "string-view-lite")
add_deps("pppp")
add_defines("PPPP_C_BUILD")
add_headerfiles(path.join(os.projectdir(), "include/pppp/capi.h"))

on_config(function (target)
    local message = check_isa()
    if message then
        raise("%s", message)
    end
    if get_config("pppp_legacy_windows") == true and not target:is_plat("mingw") then
        raise("--pppp_legacy_windows requires a mingw target")
    end
end)

-- Compile each public header on its own.
task("check_headers")
set_category("action")
set_menu({
    usage = "xmake check_headers",
    description = "Compile every public header on its own",
})
on_run(function ()
    import("core.project.project")
    local target = project.target("pppp")
    local cxx = target:tool("cxx")
    local argv = {"-std=c++98", "-fsyntax-only"}
    for _, define in ipairs(target:get("defines") or {}) do
        table.insert(argv, "-D" .. define)
    end
    for _, dir in ipairs(target:get("includedirs") or {}) do
        table.insert(argv, "-I" .. dir)
    end
    for _, pkg in pairs(target:pkgs() or {}) do
        for _, dir in ipairs(pkg:get("includedirs") or {}) do
            table.insert(argv, "-I" .. dir)
        end
        for _, dir in ipairs(pkg:get("sysincludedirs") or {}) do
            table.insert(argv, "-isystem")
            table.insert(argv, dir)
        end
    end
    for _, header in ipairs(os.files(path.join(os.projectdir(), "include/pppp/**.h"))) do
        os.execv(cxx, table.join(argv, {header}))
    end
end)
task_end()

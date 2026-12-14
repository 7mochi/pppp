local isa_check = isa_check

local function isa_engine_files()
    return os.files(path.join(os.projectdir(), "src/pppp/isa/*/engine_*.cpp"))
end

local function engine_identity(file)
    local level = path.basename(file):match("^engine_(.+)$")
    local component = path.basename(path.directory(file)):upper()

    return component, level
end

function add_isa_defines()
    for _, file in ipairs(isa_engine_files()) do
        local component, level = engine_identity(file)
        if isa_level_enabled(level) then
            add_defines("PPPP_" .. component .. "_" .. string.upper(level))
        end
    end
end

target("pppp")
    set_kind("static")

    local files = "src/pppp/**.cpp|isa/math/engine_*.cpp|isa/parser/engine_*.cpp"
    add_files(path.join(os.projectdir(), files))

    add_includedirs(path.join(os.projectdir(), "include"), {public = true})
    add_includedirs(path.join(os.projectdir(), "src"))
    add_packages("optional-lite", "variant-lite", "span-lite", "string-view-lite", {public = true})
    add_headerfiles(path.join(os.projectdir(), "include/pppp/**.h"))

    compile_flags()

    -- ISA engines
    for _, file in ipairs(isa_engine_files()) do
        local component, level = engine_identity(file)
        if isa_level_enabled(level) then
            add_defines("PPPP_" .. component .. "_" .. string.upper(level))
            add_files(file, {cxflags = isa_flags(level)})
        end
    end
target_end()

target("pppp_c")
    if is_plat("mingw") then
        set_filename("pppp_c.dll")
    end

    set_kind("shared")
    set_basename("pppp_c")

    add_files(path.join(os.projectdir(), "src/pppp/capi.cpp"))
    add_includedirs(path.join(os.projectdir(), "src"))
    add_deps("pppp")
    add_defines("PPPP_C_BUILD")
    add_headerfiles(path.join(os.projectdir(), "include/pppp/capi.h"))

    on_config(function (target)
        local message = isa_check()
        if message then
            raise("%s", message)
        end

        if get_config("pppp_legacy_windows") == true and not target:is_plat("mingw") then
            raise("--pppp_legacy_windows requires a mingw target")
        end
    end)
target_end()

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

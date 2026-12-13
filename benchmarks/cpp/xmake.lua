set_kind("binary")
set_languages("c++23")

add_requires("benchmark", "nlohmann_json", "optional-lite", "variant-lite", "span-lite", "string-view-lite")

local root = path.join(os.projectdir(), "../..")
local lib_dir = os.getenv("PPPP_LIB_DIR")

includes(path.join(root, "version.lua"))

target("pppp_bench")

add_files("bench.cpp")
add_includedirs(path.join(root, "include"))
add_linkdirs(lib_dir)
add_links("pppp_c", "pppp")
add_rpathdirs(lib_dir)
set_rundir(root)
add_defines("PPPP_VERSION=\"" .. pppp_version .. "\"")
add_packages("optional-lite", "variant-lite", "span-lite", "string-view-lite", "benchmark", "nlohmann_json")

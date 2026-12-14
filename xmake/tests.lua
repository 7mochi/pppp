add_requires("pppp-doctest 1.2.9")
add_requires("pppp-cjson", { configs = { lto = false } })

target("pppp_tests")
    set_kind("binary")
    add_deps("pppp")
    add_includedirs(path.join(os.projectdir(), "tests/support"))
    add_includedirs(path.join(os.projectdir(), "src"))
    add_packages("pppp-doctest", "pppp-cjson")
    add_files(path.join(os.projectdir(), "tests/**.cpp"))
    floating_point_flags()
    add_defines("DOCTEST_CONFIG_NO_POSIX_SIGNALS")
    add_isa_defines()

    local project_dir = os.projectdir():gsub("\\", "/")
    add_defines("PPPP_TEST_RESOURCES=\"" .. project_dir .. "/tests/resources\"")
    add_defines("PPPP_TEST_PARITY=\"" .. project_dir .. "/tests/parity/parity.json\"")
target_end()

-- C ABI test, compiled as C89.
target("pppp_capi_c_tests")
    set_kind("binary")
    set_languages("c89")

    add_deps("pppp")
    add_files(path.join(os.projectdir(), "tests/capi/api_c.c"))
target_end()

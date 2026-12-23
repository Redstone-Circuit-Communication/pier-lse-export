add_rules("mode.release")
option("levimc_repo")
    set_default("https://github.com/LiteLDev/xmake-repo.git")
    set_showmenu(true)
option_end()
add_repositories("levimc-repo " .. (get_config("levimc_repo") or "https://github.com/LiteLDev/xmake-repo.git"))
option("lrc_sdk")
    set_showmenu(true)
    set_description("Optional directory with RemoteCallAPI.h and LegacyRemoteCall.lib")
option_end()
option("target_type")
    set_default("server")
    set_values("server", "client")
    set_showmenu(true)
option_end()
local side = get_config("target_type") or "server"
local client = side == "client"
local ll_version = client and "26.60.7" or "26.60.12"
local manifest = client and "manifest.client.json" or "manifest.json"
add_requires("levilamina " .. ll_version, {configs = {target_type = side}})
if not get_config("lrc_sdk") then
    add_requires("legacyremotecall 0.23.0", {configs = {target_type = side}})
end
add_requires(client and "bedrockdata v26.60.5-client.14" or "bedrockdata v26.60.6-server.19", "prelink 0.8.8", "zlib 1.3.2")
add_requires("levibuildscript 0.6.1", "nlohmann_json v3.12.0")
set_runtimes("MD")

target("pier-lse-export")
    if client then add_defines("PIER_BUILD_CLIENT") end
    set_kind("shared")
    set_toolchains("clang-cl")
    set_languages("c++20")
    set_exceptions("cxx")
    add_defines("NOMINMAX", "UNICODE", "_HAS_CXX23=1")
    add_rules("@levibuildscript/linkrule")
    add_packages("levilamina", "nlohmann_json", "bedrockdata", "prelink", "zlib")
    if get_config("lrc_sdk") then
        add_includedirs(get_config("lrc_sdk"))
        add_linkdirs(get_config("lrc_sdk"))
        add_links("LegacyRemoteCall")
    else
        add_packages("legacyremotecall")
    end
    add_includedirs("../pier/packages/pier-abi/include")
    add_files("src/*.cpp")
    set_targetdir("build/" .. side .. "/release")
    after_build(function(target)
        local dir = "bin/" .. side .. "/pier-lse-export/"
        os.mkdir(dir)
        os.cp(target:targetfile(), dir)
        os.cp(manifest, dir .. "manifest.json")
    end)

target("bridge-tests")
    set_default(false)
    if client then add_defines("PIER_BUILD_CLIENT") end
    set_kind("binary")
    set_toolchains("clang-cl")
    set_languages("c++20")
    set_exceptions("cxx")
    add_packages("nlohmann_json")
    add_includedirs("src", "../pier/packages/pier-abi/include")
    add_files("tests/*.cpp", "src/Bridge.cpp")

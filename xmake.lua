set_xmakever("3.0.0")

-- Prebuilt CommonLibSSE-NG v16.7.0 (all runtimes, MSVC, releasedbg).
local commonlib_dir = os.getenv("COMMONLIBSSE_NG_DIR")
if not commonlib_dir or commonlib_dir == "" then
    commonlib_dir = "E:/CommonLibSSE-NG-prebuilt/v16.7.0-all-msvc"
end
if not os.isdir(commonlib_dir) then
    raise("CommonLibSSE-NG prebuilt directory not found. Set COMMONLIBSSE_NG_DIR to the v16.7.0-all-msvc folder.")
end
includes(commonlib_dir)

set_project("FasterShadowsCN")
set_version("1.0.0")
set_license("GPL-3.0-or-later")

set_arch("x64")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")

set_policy("package.requires_lock", true)
add_rules("mode.debug", "mode.releasedbg")
set_defaultmode("releasedbg")

target("FasterShadowsCN")
    add_deps("commonlibsse-ng")

    add_rules("commonlibsse-ng.plugin", {
        name = "FasterShadowsCN",
        author = "translation patch",
        description = "Runtime multi-language localization for FasterShadows.dll via external JSON."
    })

    add_files("src/**.cpp")
    add_headerfiles("include/**.h", "src/**.h")
    add_includedirs("include", "src")
    set_pcxxheader("include/PCH.h")

    after_build(function(target)
        local function deploy(dest)
            if not dest or dest == "" then return end
            os.mkdir(dest)
            local dll = target:targetfile()
            local pdb = target:symbolfile()
            local json = path.join(os.projectdir(), "data", "FasterShadowsCN.json")
            if dll and os.isfile(dll) then
                os.trycp(dll, path.join(dest, path.filename(dll)))
            end
            if pdb and os.isfile(pdb) then
                os.trycp(pdb, path.join(dest, path.filename(pdb)))
            end
            if os.isfile(json) then
                os.trycp(json, path.join(dest, "FasterShadowsCN.json"))
            end
            print("Deployed FasterShadowsCN to " .. dest)
        end

        deploy(path.join(os.projectdir(), "dist", "FasterShadowsCN", "SKSE", "Plugins"))
        local mods_dir = os.getenv("SKYRIM_MODS_FOLDER")
        if mods_dir and mods_dir ~= "" then
            local installed_dir = path.join(mods_dir, "更快的阴影Faster Shadows", "SKSE", "Plugins")
            if os.isdir(installed_dir) then
                deploy(installed_dir)
            end
        end
    end)

set_project("vk")
set_version("0.1.0")
set_languages("c11", "c++20")

add_rules("mode.debug", "mode.release")
set_warnings("all", "extra")

option("windows_deps")
    set_showmenu(true)
    set_description("Prefix containing the Windows MinGW dependency tree")
option_end()

option("runtime_shaderc")
    set_default(true)
    set_showmenu(true)
    set_description("Compile user GLSL at runtime using shaderc")
option_end()

option("box3d_dir")
    set_showmenu(true)
    set_description("box3d prefix with include/ and lib, defaults to BOX3D_DIR, enables the example")
option_end()

local windows = is_plat("mingw", "windows")
local windows_deps = get_config("windows_deps")
local shaderc_link = windows and "shaderc_shared" or "shaderc"
local box3d_dir = get_config("box3d_dir") or os.getenv("BOX3D_DIR")
if windows then
    add_ldflags("-static-libgcc")
end

local sodium_shaders = {
    {source = "lib/shaders/sodium.vert", name = "kSodiumVertexSpirv"},
    {source = "lib/shaders/sodium.frag", name = "kSodiumFragmentSpirv"},
    {source = "lib/shaders/sodium3d.vert", name = "kSodium3DVertexSpirv"},
    {source = "lib/shaders/sodium3d.frag", name = "kSodium3DFragmentSpirv"},
    {source = "lib/shaders/sodium_instanced.vert", name = "kSodiumInstancedVertexSpirv"},
}

target("sodium")
    set_kind("static")
    add_files("lib/sodium.c", "lib/sodium_gameplay.c", "lib/sodium_math.c",
              "lib/sodium_camera.c", "lib/sodium_color.c", "lib/sodium_text_input.c",
              "lib/sodium_input.c", "lib/sodium_settings.c", "lib/sodium_assets.c")
    add_cleanfiles("lib/sodium_spirv.h")
    add_includedirs("include", {public = true})
    add_includedirs("lib")
    add_links("SDL3", "SDL3_image", "SDL3_ttf", {public = true})
    if has_config("runtime_shaderc") then
        add_links(shaderc_link)
    else
        add_defines("SODIUM_NO_SHADERC", {public = true})
    end
    if windows then
        add_links("vulkan-1", {public = true})
        if windows_deps then
            add_sysincludedirs(path.join(windows_deps, "include"))
            add_linkdirs(path.join(windows_deps, "lib"))
        end
    else
        add_links("vulkan", "m", {public = true})
    end
    before_build(function (target)
        local function write_if_changed(filename, content)
            if os.isfile(filename) and io.readfile(filename) == content then
                return
            end
            io.writefile(filename, content)
        end

        local function spirv_words(filename)
            local text = os.iorunv("od", {"-An", "-v", "-tx1", filename})
            local bytes = {}
            for hex in text:gmatch("%x%x") do
                bytes[#bytes + 1] = tonumber(hex, 16)
            end
            assert(#bytes > 0 and #bytes % 4 == 0, "invalid spirv " .. filename)
            local words = {}
            for index = 1, #bytes, 4 do
                local word = bytes[index] | (bytes[index + 1] << 8) |
                             (bytes[index + 2] << 16) | (bytes[index + 3] << 24)
                words[#words + 1] = string.format("0x%08x", word)
            end
            return words
        end

        local function spirv_header(entries)
            local lines = {"#ifndef SODIUM_SPIRV_H", "#define SODIUM_SPIRV_H", "", "#include <stdint.h>", ""}
            for _, entry in ipairs(entries) do
                local words = spirv_words(entry.file)
                table.insert(lines, "static const uint32_t " .. entry.name .. "[] = {")
                table.insert(lines, "    " .. table.concat(words, ", "))
                table.insert(lines, "};")
                table.insert(lines, "")
            end
            table.insert(lines, "#endif")
            table.insert(lines, "")
            return table.concat(lines, "\n")
        end

        local outdir = target:targetdir()
        os.mkdir(outdir)
        local entries = {}
        for _, shader in ipairs(sodium_shaders) do
            local output = path.join(outdir, path.filename(shader.source) .. ".spv")
            os.execv("glslc", {"-O", "-o", output, shader.source})
            table.insert(entries, {file = output, name = shader.name})
        end
        write_if_changed("lib/sodium_spirv.h", spirv_header(entries))
    end)

target("sodium_audio")
    set_kind("static")
    add_files("lib/sodium_audio.c")
    add_includedirs("include", {public = true})
    add_links("SDL3", "vorbisfile", "vorbis", "ogg", {public = true})
    if windows then
        if windows_deps then
            add_sysincludedirs(path.join(windows_deps, "include"))
            add_linkdirs(path.join(windows_deps, "lib"))
        end
    else
        add_links("m", {public = true})
    end

target("sodium_imgui")
    set_kind("static")
    add_files("extensions/imgui/sodium_imgui.cpp",
              "extensions/imgui/imgui/imgui.cpp",
              "extensions/imgui/imgui/imgui_demo.cpp",
              "extensions/imgui/imgui/imgui_draw.cpp",
              "extensions/imgui/imgui/imgui_tables.cpp",
              "extensions/imgui/imgui/imgui_widgets.cpp")
    add_includedirs("extensions/imgui", {public = true})
    add_deps("sodium")

target("imgui_example")
    set_kind("binary")
    add_files("examples/imgui.cpp")
    add_deps("sodium_imgui")
    if not windows then
        add_links("m")
    end

target("shapes")
    set_kind("binary")
    add_files("examples/shapes.c")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

target("game")
    set_kind("binary")
    add_files("examples/game.c")
    add_deps("sodium")

for _, name in ipairs({"camera", "mesh", "text", "blend", "msaa", "effects", "textinput",
                        "atlas", "window", "image", "input", "world3d", "gltf", "skinned",
                        "space", "shadow"}) do
    target(name)
        set_kind("binary")
        add_files("examples/" .. name .. ".c")
        add_deps("sodium")
        if not windows then
            add_links("m")
        end
end

if box3d_dir then
    target("box3d")
        set_kind("binary")
        add_files("examples/box3d.c")
        add_deps("sodium")
        add_includedirs(path.join(box3d_dir, "include"))
        add_linkdirs(path.join(box3d_dir, "lib"))
        add_links("box3d")
        if not windows then
            add_links("m")
        end
end

target("demo")
    set_kind("binary")
    add_files("examples/demo.c")
    add_deps("sodium", "sodium_audio")
    if not windows then
        add_links("m")
    end
    after_build(function (target)
        os.cp("examples/assets", path.join(target:targetdir(), "assets"))
    end)

target("test_audio")
    set_kind("binary")
    add_files("tests/test_audio.c")
    add_deps("sodium_audio")
    if not windows then
        add_links("m")
    end

target("test_graphics")
    set_kind("binary")
    add_files("tests/test_graphics.c")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

target("test_fuzz")
    set_kind("binary")
    add_files("tests/test_fuzz.c")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

target("test_gameplay")
    set_kind("binary")
    add_files("tests/test_gameplay.c")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

target("test_text_input")
    set_kind("binary")
    add_files("tests/test_text_input.c")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

target("test_input")
    set_kind("binary")
    add_files("tests/test_input.c")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

target("test_imgui")
    set_kind("binary")
    add_files("tests/test_imgui.cpp")
    add_deps("sodium_imgui")
    if not windows then
        add_links("m")
    end

target("test_cpp")
    set_kind("binary")
    set_languages("c++20")
    add_files("tests/test_cpp.cpp")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

if is_plat("linux") or is_plat("macosx") then
    target("test_oom")
        set_kind("binary")
        add_files("tests/test_oom.c")
        add_deps("sodium")
        add_links("m")
        if is_plat("linux") then
            add_ldflags("-Wl,--wrap=malloc", "-Wl,--wrap=calloc", "-Wl,--wrap=realloc")
        end
end

target("bench")
    set_kind("binary")
    add_files("bench/bench.c")
    add_deps("sodium")
    if not windows then
        add_links("m")
    end

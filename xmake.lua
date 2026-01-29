set_project("webgpu_project")
add_rules("mode.debug", "mode.release")
set_defaultmode("debug")
-- Custom build rule to start a simple HTTP server
rule("run_server")
    on_run(function (target)
        import("core.base.task")
        task.run("start_server")
    end)

-- Task to start a simple HTTP server and print the URL
task("start_server")
    on_run(function ()
        local url = "http://localhost:8000/wasm/wasm32/release/renderer.html"
        print("Starting server at " .. url)
        os.exec("python3 -m http.server --directory build 8000")
    end)
target("cimgui")
    set_kind("static")
    set_languages("cxx11")
    add_files("vendors/cimgui/*.cpp")
    add_files("vendors/cimgui/imgui/*.cpp")
    add_headerfiles("vendors/cimgui/cimgui.h")
    add_includedirs("vendors/cimgui", {public = true})
    add_includedirs("vendors/cimgui/imgui", {public = true})

--=== RULE: shaders
rule("process_shaders")
    set_extensions(".glsl")
    before_buildcmd_file(function (target, batchcmds, shaderfile, opt)
        import("lib.detect.find_tool")
        local headerdir = path.join(target:autogendir(), "shaders")
        local name = path.basename(shaderfile)
        local ext = path.extension(shaderfile)
        local headerfile = path.join(headerdir, string.format("%s%s.h", name, ext))
        local cmd = "./tools/sokol-tools/osx_arm64/sokol-shdc"
        target:add('includedirs', headerdir)
        batchcmds:mkdir(headerdir)
        batchcmds:show_progress(opt.progress, "${color.build.object} generating headers for %s", shaderfile)
        batchcmds:vrunv(cmd, {"--input", shaderfile, "--output", headerfile, "--slang", "glsl410:hlsl5:metal_macos:wgsl"})
        batchcmds:add_depfiles(shaderfile)
        batchcmds:set_depmtime(os.mtime(headerfile))
        batchcmds:set_depcache(target:dependfile(headerfile))
    end)
rule_end()

target("renderer")
    add_files('shaders/*.glsl')
    add_rules("process_shaders")
    set_kind("binary")
    set_languages("c99")
    add_files("src/*.c")
    add_includedirs("src/includes", {public = true})
    add_defines("SOKOL_IMPL","SOKOL_DEBUG","USE_DBG_UI","flecs_EXPORT")
    add_defines("SOKOL_TRACE_HOOKS")
    add_deps("cimgui")
    add_cxflags("-Wno-typedef-redefinition")
    if is_plat("windows") then
        -- Windows-specific configurations
        add_defines("SOKOL_D3D11")
        add_syslinks("user32", "gdi32", "shell32")
        add_ldflags("/SUBSYSTEM:CONSOLE", {force = true})
    elseif is_plat("linux") then
        -- Linux-specific configurations
        add_defines("SOKOL_GLCORE")
        add_syslinks("X11", "GL", "pthread", "dl")
    elseif is_plat("macosx") then
        -- macOS-specific configurations
        add_defines("SOKOL_METAL")
        add_frameworks("Cocoa", "QuartzCore", "IOKit", "CoreVideo", "Metal", "MetalKit")
        add_cxflags("-x objective-c")
    elseif is_plat("wasm") then
        -- Emscripten (WebAssembly) specific configurations
        add_defines("SOKOL_WGPU")
        add_ldflags("-sWASM=1", {force = true})
        add_ldflags("-sUSE_WEBGPU=1", {force = true})
        add_ldflags("--shell-file=html/shell.html", {force = true})
        add_rules("run_server")
    end


// Zig build of the Tekken Overlay rebuild.
// Written for zig 0.17; the build-script API changes between zig releases.
//
//   zig build                          -> zig-out/bin/dwmapi.dll, zig-out/bin/TekkenOverlay/
//   zig build -Dinjector               also builds the optional injector, TekkenOverlay.exe
//   zig build test                     -> unit and proxy tests (through Wine when not on Windows)
//   zig build preview [-Dpreview-settings=<yaml>]  -> zig-out/preview/preview-*.png (Linux + Wine)
//   zig build -Doptimize=debug         (default fast)
//   zig build -Dversion=1.3 -Dupdate-url=http://127.0.0.1:8765   updater test build (see docs/codebase.md)
//
// There is no globbing: when adding a .cpp file to overlay, add it to `overlay_sources` below.
const std = @import("std");

// The version of this build. Bump it for every release: the updater offers a release only when update.txt
// names a higher version, and tools/make_update.py reads it back from the DLL.
const overlay_version = "1.2";

const yaml_cpp_sources = [_][]const u8{
    "binary.cpp",      "convert.cpp",     "depthguard.cpp",      "directives.cpp",  "emit.cpp",
    "emitfromevents.cpp", "emitter.cpp",  "emitterstate.cpp",    "emitterutils.cpp", "exceptions.cpp",
    "exp.cpp",         "memory.cpp",      "nodebuilder.cpp",     "node.cpp",        "node_data.cpp",
    "nodeevents.cpp",  "null.cpp",        "ostream_wrapper.cpp", "parse.cpp",       "parser.cpp",
    "regex_yaml.cpp",  "scanner.cpp",     "scanscalar.cpp",      "scantag.cpp",     "scantoken.cpp",
    "simplekey.cpp",   "singledocparser.cpp", "stream.cpp",      "tag.cpp",
};

// Everything in overlay except dllmain.cpp (that goes into the DLL itself).
const overlay_sources = [_][]const u8{
    "core/Diagnostics.cpp",
    "core/FramePacer.cpp",
    "core/Memory.cpp",
    "core/Paths.cpp",
    "core/SettingsFile.cpp",
    "game/GameAddresses.cpp",
    "game/Gameplay.cpp",
    "game/GameThread.cpp",
    "game/Materials.cpp",
    "game/NetDiagnostics.cpp",
    "game/RenderWatch.cpp",
    "game/ObjectScanner.cpp",
    "game/Unreal.cpp",
    "menu/Menu.cpp",
    "menu/Pages.cpp",
    "menu/Widgets.cpp",
    "mods/Console.cpp",
    "mods/Dlss.cpp",
    "mods/FovChanger.cpp",
    "mods/FpsUnlocker.cpp",
    "mods/GlassFix.cpp",
    "mods/GraphicsSettings.cpp",
    "mods/HudHider.cpp",
    "mods/Interpolation.cpp",
    "mods/Lights.cpp",
    "mods/MenuFont.cpp",
    "mods/NetworkLag.cpp",
    "mods/PerformanceTweaks.cpp",
    "mods/ShowFlags.cpp",
    "mods/Updater.cpp",
    "mods/Upscaling.cpp",
    "mods/Watermark.cpp",
    "Overlay.cpp",
    "render/D3D12Hook.cpp",
    "render/FsrUpscaler.cpp",
    "render/InputClamp.cpp",
    "render/GpuProfiler.cpp",
    "render/WindowHook.cpp",
    "update/Client.cpp",
    "update/Http.cpp",
    "update/Manifest.cpp",
};

const common_defines = [_][]const u8{ "-DWIN32_LEAN_AND_MEAN", "-DNOMINMAX" };
// zig's bundled libc++ headers trip clang's nullability warning everywhere; it is noise.
const project_cxx_flags = [_][]const u8{ "-std=c++20", "-Wno-nullability-completeness" } ++ common_defines;
const third_party_cxx_flags = [_][]const u8{ "-std=c++20", "-w" } ++ common_defines;
const third_party_c_flags = [_][]const u8{"-w"} ++ common_defines;

const Context = struct {
    b: *std.Build,
    target: std.Build.ResolvedTarget,
    optimize: std.builtin.OptimizeMode,

    fn module(ctx: Context) *std.Build.Module {
        return ctx.b.createModule(.{
            .target = ctx.target,
            .optimize = ctx.optimize,
            .link_libc = true,
            .link_libcpp = true,
            .strip = ctx.optimize != .debug,
            // zig enables UBSan traps for C/C++ in Debug; the vendored libraries are not UBSan-clean.
            .sanitize_c = .off,
        });
    }

    fn staticLibrary(ctx: Context, name: []const u8, root: []const u8, files: []const []const u8, flags: []const []const u8) *std.Build.Step.Compile {
        const m = ctx.module();
        m.addCSourceFiles(.{ .root = ctx.b.path(root), .files = files, .flags = flags });
        return ctx.b.addLibrary(.{ .linkage = .static, .name = name, .root_module = m });
    }

    // Header search paths shared by everything that includes the vendored libraries (as -isystem).
    fn addThirdPartyIncludes(ctx: Context, m: *std.Build.Module) void {
        for ([_][]const u8{
            "third_party/imgui",          "third_party/imgui/backends", "third_party/minhook/include",
            "third_party/yaml-cpp/include", "third_party/loguru", "third_party/fidelityfx",
        }) |dir| m.addSystemIncludePath(ctx.b.path(dir));
        m.addCMacro("YAML_CPP_STATIC_DEFINE", "1");
        m.addCMacro("LOGURU_WITH_STREAMS", "1");
    }
};

// A Fail step when a third_party submodule is not at the commit
// pinned by this repo ("+" differs from the pin, "-" not initialised, "U" conflict). A deliberate
// upgrade passes once staged (git add third_party/<lib>); see docs/codebase.md section 10.
// Returns null when the pins match or there is no git checkout to compare against.
fn checkSubmodules(b: *std.Build) ?*std.Build.Step {
    var code: u8 = undefined;
    const root = b.root.toString(b.allocator) catch @panic("OOM");
    // zig 0.17 caches the result of running build.zig; git state is invisible to that cache, so
    // without this a stale "pins match" result would be reused after a submodule moves.
    b.graph.poisonCache();
    const status = b.runAllowFail(&.{ "git", "-C", root, "submodule", "status" }, &code, .ignore) catch
        return null;
    var drift: std.ArrayList(u8) = .empty;
    var lines = std.mem.tokenizeScalar(u8, status, '\n');
    while (lines.next()) |line|
        if (line[0] == '+' or line[0] == '-' or line[0] == 'U')
            drift.print(b.allocator, "\n  {s}", .{line}) catch @panic("OOM");
    if (drift.items.len == 0) return null;
    return &b.addFail(b.fmt("Submodules do not match the pinned commits:{s}\n" ++
        "Restore them with:  git submodule update --init --recursive\n" ++
        "(To upgrade a library on purpose, see docs/codebase.md section 10.)", .{drift.items})).step;
}

fn fileExists(b: *std.Build, path: []const u8) bool {
    b.graph.poisonCache(); // see checkSubmodules
    const root = b.root.toString(b.allocator) catch @panic("OOM");
    std.Io.Dir.cwd().access(b.graph.io, b.fmt("{s}/{s}", .{ root, path }), .{}) catch return false;
    return true;
}

pub fn build(b: *std.Build) void {
    const ctx = Context{
        .b = b,
        .target = b.standardTargetOptions(.{
            .default_target = .{ .cpu_arch = .x86_64, .os_tag = .windows, .abi = .gnu },
        }),
        .optimize = b.option(std.builtin.OptimizeMode, "optimize", "Optimization mode (default fast)") orelse .fast,
    };

    // ---- vendored libraries (unmodified sources) -------------------------------------------
    const imgui = ctx.staticLibrary("imgui", "third_party/imgui", &.{
        "imgui.cpp", "imgui_draw.cpp", "imgui_tables.cpp", "imgui_widgets.cpp",
    }, &third_party_cxx_flags);
    imgui.root_module.addIncludePath(b.path("third_party/imgui"));

    // DX12 + Win32 backends: only the DLL links these (the UI preview stubs the one call it needs).
    const imgui_backends = ctx.staticLibrary("imgui_backends", "third_party/imgui/backends", &.{
        "imgui_impl_win32.cpp", "imgui_impl_dx12.cpp",
    }, &third_party_cxx_flags);
    imgui_backends.root_module.addIncludePath(b.path("third_party/imgui"));

    const minhook = ctx.staticLibrary("minhook", "third_party/minhook/src", &.{
        "buffer.c", "hook.c", "trampoline.c", "hde/hde64.c",
    }, &third_party_c_flags);
    minhook.root_module.addIncludePath(b.path("third_party/minhook/include"));

    const yaml_cpp = ctx.staticLibrary("yaml-cpp", "third_party/yaml-cpp/src", &yaml_cpp_sources, &third_party_cxx_flags);
    yaml_cpp.root_module.addIncludePath(b.path("third_party/yaml-cpp/include"));
    yaml_cpp.root_module.addCMacro("YAML_CPP_STATIC_DEFINE", "1");

    const loguru = ctx.staticLibrary("loguru", "third_party/loguru", &.{"loguru.cpp"}, &third_party_cxx_flags);
    loguru.root_module.addCMacro("LOGURU_WITH_STREAMS", "1");
    loguru.root_module.addCMacro("LOGURU_STACKTRACES", "0");

    // ---- overlay_core: all of overlay except DllMain (shared by the DLL, tests, preview) --
    const core = ctx.staticLibrary("overlay_core", "overlay", &overlay_sources, &project_cxx_flags);
    core.root_module.addIncludePath(b.path("overlay"));
    // For testing the updater against a local server; releases use overlay_version and GitHub.
    const version = b.option([]const u8, "version", "Overrides overlay_version (updater tests only)") orelse overlay_version;
    core.root_module.addCMacro("OVERLAY_VERSION", b.fmt("\"{s}\"", .{version}));
    if (b.option([]const u8, "update-url", "Releases URL the updater reads instead of GitHub's (updater tests only)")) |url|
        core.root_module.addCMacro("OVERLAY_UPDATE_URL", b.fmt("\"{s}\"", .{url}));
    ctx.addThirdPartyIncludes(core.root_module);

    const linkCore = struct {
        fn f(m: *std.Build.Module, libs: []const *std.Build.Step.Compile) void {
            for (libs) |lib| m.linkLibrary(lib);
            for ([_][]const u8{ "bcrypt", "winhttp", "shell32", "ole32" }) |lib| m.linkSystemLibrary(lib, .{});
        }
    }.f;
    const core_libs = [_]*std.Build.Step.Compile{ core, imgui, minhook, yaml_cpp, loguru };

    // ---- Tekken8Overlay.dll -----------------------------------------------------------------
    const dll_module = ctx.module();
    dll_module.addCSourceFiles(.{ .root = b.path("overlay"), .files = &.{"dllmain.cpp"}, .flags = &project_cxx_flags });
    dll_module.addIncludePath(b.path("overlay"));
    ctx.addThirdPartyIncludes(dll_module);
    linkCore(dll_module, &core_libs);
    dll_module.linkLibrary(imgui_backends);
    const dll_libs = [_][]const u8{ "d3d12", "d3d11", "dxgi", "d3dcompiler_47", "imm32", "user32", "gdi32", "shell32", "dwmapi", "ole32" };
    for (dll_libs) |lib| dll_module.linkSystemLibrary(lib, .{});
    const dll = b.addLibrary(.{ .linkage = .dynamic, .name = "Tekken8Overlay", .root_module = dll_module });
    // zig-out/bin mirrors the game folder: dwmapi.dll next to the exe, the rest in TekkenOverlay/.
    const overlay_dir: std.Build.InstallDir = .{ .custom = "bin/TekkenOverlay" };
    b.getInstallStep().dependOn(&b.addInstallArtifact(dll, .{
        .dest_dir = .{ .override = overlay_dir },
        .implib_dir = .disabled,
        .pdb_dir = .disabled,
    }).step);

    // AMD's FSR DLL and its license, which must go with it; both are optional and not in git.
    const fsr_files = [_][]const u8{ "amd_fidelityfx_upscaler_dx12.dll", "amd_fidelityfx_LICENSE.txt" };
    for (fsr_files) |name| {
        if (!fileExists(b, b.fmt(".private/{s}", .{name}))) break;
    } else for (fsr_files) |name|
        b.getInstallStep().dependOn(&b.addInstallFileWithDir(b.path(b.fmt(".private/{s}", .{name})), overlay_dir, name).step);

    // ---- dwmapi.dll: proxy that loads the overlay without the injector ------------------------
    const proxy_module = ctx.module();
    proxy_module.addCSourceFiles(.{ .root = b.path("proxy"), .files = &.{ "dwmapi_proxy.cpp", "update.cpp" }, .flags = &project_cxx_flags });
    proxy_module.addObjectFile(b.path("proxy/dwmapi.def")); // dwmapi's export names and ordinals (tools/gen_dwmapi_proxy.py)
    const proxy = b.addLibrary(.{ .linkage = .dynamic, .name = "dwmapi", .root_module = proxy_module });
    b.getInstallStep().dependOn(&b.addInstallArtifact(proxy, .{ .implib_dir = .disabled, .pdb_dir = .disabled }).step);

    // ---- TekkenOverlay.exe (injector) --------------------------------------------------------
    var injector: ?*std.Build.Step.Compile = null;
    if (b.option(bool, "injector", "Also build TekkenOverlay.exe, the optional injector (default false)") orelse false) {
        const exe_module = ctx.module();
        exe_module.addCSourceFiles(.{ .root = b.path("injector"), .files = &.{"main.cpp"}, .flags = &project_cxx_flags });
        exe_module.linkSystemLibrary("psapi", .{});
        const exe = b.addExecutable(.{ .name = "TekkenOverlay", .root_module = exe_module });
        b.getInstallStep().dependOn(&b.addInstallArtifact(exe, .{ .dest_dir = .{ .override = overlay_dir }, .pdb_dir = .disabled }).step);
        injector = exe;
    }

    // ---- tests: zig build test ----------------------------------------------------------------
    const test_step = b.step("test", "Build and run the scanner, math, frame pacer and proxy tests (via Wine off Windows)");
    const host_is_windows = b.graph.host.result.os.tag == .windows;
    for ([_][]const u8{ "scanner_test", "transform_math_test", "frame_pacer_test", "interpolation_test", "show_flags_test", "fsr_upscaler_test", "gpu_profiler_test", "menu_test", "tweaks_test", "net_diagnostics_test", "d3d12_hook_test", "update_test", "input_clamp_test" }) |name| {
        const m = ctx.module();
        m.addCSourceFiles(.{ .root = b.path("tests"), .files = &.{b.fmt("{s}.cpp", .{name})}, .flags = &project_cxx_flags });
        m.addIncludePath(b.path("overlay"));
        m.addCMacro("OVERLAY_VERSION", "\"" ++ overlay_version ++ "\"");
        ctx.addThirdPartyIncludes(m);
        linkCore(m, &core_libs);
        if (std.mem.eql(u8, name, "d3d12_hook_test")) {
            m.linkLibrary(imgui_backends);
            for (dll_libs) |lib| m.linkSystemLibrary(lib, .{});
        }
        const t = b.addExecutable(.{ .name = name, .root_module = m });
        const run = if (host_is_windows) b.addRunArtifact(t) else blk: {
            const r = b.addSystemCommand(&.{"wine"});
            r.addArtifactArg(t);
            r.setEnvironmentVariable("WINEDEBUG", "-all");
            break :blk r;
        };
        // Inherit stdio: the step then fails only on a non-zero exit code. (In "check" mode the
        // programs' log lines on stderr, e.g. loguru's warnings, fail the step.)
        run.stdio = .inherit;
        test_step.dependOn(&run.step);
    }

    // ---- submodule pin check: every compile step waits for it ---------------------------------
    if (checkSubmodules(b)) |fail| {
        for ([_]*std.Build.Step.Compile{ imgui, imgui_backends, minhook, yaml_cpp, loguru, core, dll, proxy }) |c|
            c.step.dependOn(fail);
        if (injector) |exe| exe.step.dependOn(fail);
    }

    // ---- proxy test: a fake game folder with the proxy and a stand-in overlay ------------------
    const marker_module = ctx.module();
    marker_module.addCSourceFiles(.{ .root = b.path("tests"), .files = &.{"marker_dll.cpp"}, .flags = &project_cxx_flags });
    const marker = b.addLibrary(.{ .linkage = .dynamic, .name = "marker", .root_module = marker_module });
    const proxy_test_module = ctx.module();
    proxy_test_module.addCSourceFiles(.{ .root = b.path("tests"), .files = &.{"dwmapi_proxy_test.cpp"}, .flags = &project_cxx_flags });
    const proxy_test = b.addExecutable(.{ .name = "dwmapi_proxy_test", .root_module = proxy_test_module });
    const run_proxy_test = if (host_is_windows) b.addRunArtifact(proxy_test) else blk: {
        const r = b.addSystemCommand(&.{"wine"});
        r.addArtifactArg(proxy_test);
        r.setEnvironmentVariable("WINEDEBUG", "-all");
        r.setEnvironmentVariable("WINEDLLOVERRIDES", "dwmapi=n,b"); // the same override Proton needs
        break :blk r;
    };
    run_proxy_test.addArtifactArg(proxy);
    run_proxy_test.addArtifactArg(marker);
    run_proxy_test.stdio = .inherit;
    test_step.dependOn(&run_proxy_test.step);

    // ---- UI preview: zig build preview ----------------------------------------------------------
    const preview_module = ctx.module();
    preview_module.addCSourceFiles(.{ .root = b.path("tests"), .files = &.{"ui_preview.cpp"}, .flags = &project_cxx_flags });
    preview_module.addIncludePath(b.path("overlay"));
    ctx.addThirdPartyIncludes(preview_module);
    linkCore(preview_module, &core_libs);
    const ui_preview = b.addExecutable(.{ .name = "ui_preview", .root_module = preview_module });

    // Without -Dpreview-settings the pages are rendered with default settings.
    const settings = b.option([]const u8, "preview-settings", "Settings file rendered by `zig build preview`");
    // Linux/macOS host + Wine only. Renders into a build-cache directory that is then installed to
    // zig-out/preview (the install prefix is not known while build.zig runs).
    const preview = b.addSystemCommand(&.{
        "sh", "-c",
        \\set -e
        \\exe="$(realpath "$1")"; py="$(realpath "$4")"   # zig may pass paths relative to the project root
        \\mkdir -p "$2" && rm -f "$2/preview-settings.yaml"
        \\if [ -n "$3" ]; then cp "$3" "$2/preview-settings.yaml"; fi
        \\cd "$2"
        \\WINEDEBUG=-all wine "$exe" preview-settings.yaml preview
        \\for page in display-settings misc engine-show-flags update-notice; do
        \\  python3 -I "$py" "preview-$page.rgba" "preview-$page.png"
        \\done
        ,
        "preview",
    });
    preview.addArtifactArg(ui_preview);
    const rendered = preview.addOutputDirectoryArg("preview");
    if (settings) |file| preview.addFileArg(b.graph.cwdRelativePath(file)) else preview.addArg("");
    preview.addFileArg(b.path("tools/rgba_to_png.py"));
    preview.has_side_effects = true;
    preview.stdio = .inherit;
    const install_preview = b.addInstallDirectory(.{
        .source_dir = rendered,
        .install_dir = .prefix,
        .install_subdir = "preview",
        .include_extensions = &.{".png"},
    });
    b.step("preview", "Render the Settings window offscreen to zig-out/preview/*.png (Wine)").dependOn(&install_preview.step);

    // Offline pattern tool, written in Odin; only this step needs the Odin compiler.
    const build_patterns = b.addSystemCommand(&.{ "odin", "build", "tools/patterns", "-o:speed" });
    const patterns_exe = build_patterns.addPrefixedOutputFileArg("-out:", "patterns");
    build_patterns.has_side_effects = true; // zig can't see the .odin sources
    const run_patterns = std.Build.Step.Run.create(b, "run patterns");
    run_patterns.addFileArg(patterns_exe);
    run_patterns.addPassthruArgs();
    run_patterns.setCwd(b.path("."));
    run_patterns.has_side_effects = true;
    run_patterns.stdio = .inherit;
    b.step("patterns", "Check byte patterns against a game exe: zig build patterns -- check <exe>").dependOn(&run_patterns.step);
}

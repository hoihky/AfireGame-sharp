#include "afire/engine/Engine.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/scripting/CoreClrHost.hpp"
#include "afire/scripting/ManagedGameBridge.hpp"
#include "afire/scripting/AfireInterop.h"

#include <filesystem>
#include <iostream>
#include <string>

namespace {

namespace fs = std::filesystem;

AfireManagedGameCallbacks g_callbacks{};
bool g_gameRegistered = false;

constexpr const char* kHelloCsGameDebugRuntimeConfig =
        "scripting/samples/HelloCsGame/bin/Debug/net8.0/HelloCsGame.runtimeconfig.json";
constexpr const char* kHelloCsGameDebugAssembly =
        "scripting/samples/HelloCsGame/bin/Debug/net8.0/HelloCsGame.dll";
constexpr const char* kHelloCsGameReleaseRuntimeConfig =
        "scripting/samples/HelloCsGame/bin/Release/net8.0/HelloCsGame.runtimeconfig.json";
constexpr const char* kHelloCsGameReleaseAssembly =
        "scripting/samples/HelloCsGame/bin/Release/net8.0/HelloCsGame.dll";

[[nodiscard]] fs::path FindRepoRoot() {
    fs::path dir = fs::current_path();
    for (int depth = 0; depth < 12; ++depth) {
        if (fs::exists(dir / "CMakeLists.txt") && fs::exists(dir / "scripting" / "samples" / "HelloCsGame")) {
            return dir;
        }
        if (!dir.has_parent_path() || dir == dir.parent_path()) {
            break;
        }
        dir = dir.parent_path();
    }
    return fs::current_path();
}

[[nodiscard]] std::string ResolveExistingPath(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return {};
    }
    const fs::path input(path);
    if (fs::exists(input)) {
        return fs::absolute(input).string();
    }
    const fs::path fromCwd = fs::current_path() / input;
    if (fs::exists(fromCwd)) {
        return fs::absolute(fromCwd).string();
    }
    const fs::path fromRepo = FindRepoRoot() / input;
    if (fs::exists(fromRepo)) {
        return fs::absolute(fromRepo).string();
    }
    return {};
}

int RegisterManagedGame(const AfireManagedGameCallbacks* callbacks) {
    if (callbacks == nullptr || callbacks->onAttach == nullptr || callbacks->onUpdate == nullptr) {
        return -1;
    }
    g_callbacks = *callbacks;
    g_gameRegistered = true;
    return 0;
}

}  // namespace

extern "C" AFIRE_SCRIPT_API int afire_script_host_run(int argc, const char* const* argv) {
    const char* runtimeConfigArg = (argc >= 2) ? argv[1] : nullptr;
    const char* assemblyArg = (argc >= 3) ? argv[2] : nullptr;
    if (runtimeConfigArg == nullptr) {
        runtimeConfigArg = ResolveExistingPath(kHelloCsGameDebugRuntimeConfig).empty()
                                   ? kHelloCsGameReleaseRuntimeConfig
                                   : kHelloCsGameDebugRuntimeConfig;
    }
    if (assemblyArg == nullptr) {
        assemblyArg = ResolveExistingPath(kHelloCsGameDebugAssembly).empty() ? kHelloCsGameReleaseAssembly
                                                                             : kHelloCsGameDebugAssembly;
    }

    const std::string runtimeConfigPath = ResolveExistingPath(runtimeConfigArg);
    const std::string assemblyPath = ResolveExistingPath(assemblyArg);
    if (runtimeConfigPath.empty() || assemblyPath.empty()) {
        std::cerr << "Could not find managed game files.\n"
                  << "  runtimeconfig: " << runtimeConfigArg << '\n'
                  << "  assembly:      " << assemblyArg << '\n'
                  << "Build HelloCsGame first:\n"
                  << "  dotnet build scripting/samples/HelloCsGame/HelloCsGame.csproj -c Release\n"
                  << "Or build CMake target AfireScriptingBuild.\n"
                  << "Working directory should be AFIRE_ENGINE_ROOT (engine repo, for assets/).\n";
        return 2;
    }

    AfireHostApi hostApi{};
    hostApi.structSize = sizeof(AfireHostApi);
    hostApi.registerManagedGame = RegisterManagedGame;

    Afire::CoreClrHost::Options options;
    options.runtimeConfigPath = runtimeConfigPath;
    options.assemblyPath = assemblyPath;
    // Default entry: <AsmName>.GameEntry, <AsmName> — matches HelloCsGame / PlatformerCsGame samples.
    {
        const std::string stem = fs::path(assemblyPath).stem().string();
        if (!stem.empty()) {
            options.typeName = stem + ".GameEntry, " + stem;
        }
    }
    if (argc >= 5) {
        options.typeName = argv[3];
        options.methodName = argv[4];
    }

    Afire::CoreClrHost host(std::move(options));
    std::string error;
    if (!host.LoadAndInitialize(hostApi, error)) {
        std::cerr << "CoreCLR host failed: " << error << '\n';
        return 1;
    }

    if (!g_gameRegistered) {
        std::cerr << "Managed game did not register callbacks.\n";
        return 1;
    }

    auto game = Afire::MakeUnique<Afire::ManagedGameBridge>();
    game->SetCallbacks(g_callbacks);
    Afire::Engine engine(Afire::UniquePtr<Afire::IGame>(game.Release()));
    engine.Run();
    return 0;
}

int main(int argc, char** argv) {
    return afire_script_host_run(argc, const_cast<const char* const*>(argv));
}

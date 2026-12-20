> **Disclaimer:** This project is an experimental, work-in-progress prototype built with the help of "vibe coding". Things will break. Features are currently missing, and the build scripts might not work at all. It is shared purely for educational or entertainment purposes.

> **Name change (19 Dec 2026):** The engine was renamed from **Spark** to **Afire**. This repository was formerly **spark-sharp** and is now **afire-sharp**.

# AfireSharp

C# scripting and interop for the [Afire](https://github.com/hoihky/AfireGame) C++ engine.

This repository owns:

- **AfireInterop** — C ABI shared library (`native/`) built against **AfireEngine**
- **Afire.Bindings** — generated P/Invoke + component mirrors (`scripting/bindings/`)
- **Afire.Scripting** — managed game bootstrap (`scripting/Afire.Scripting/`)
- **Tools** — bindgen and C# codegen (`tools/`)

Codegen reads **`component-script-catalog.json`** and component headers from **AFIRE_ENGINE_ROOT** (`include/afire/ecs/components`).

## Prerequisites

- CMake ≥ 3.28, C++23, Vulkan SDK (same as Afire engine)
- **.NET 8 SDK**
- Sibling checkout: `afire-sharp` next to `afire`, or set **`AFIRE_ENGINE_ROOT`**

## Build

```bash
export AFIRE_ENGINE_ROOT=/path/to/afire   # optional if ../afire exists; see docs/PATHS_AND_PRIVACY.md

cmake --preset debug
cmake --build cmake-build-debug --target AfireInterop AfireScriptHost AfireHelloCsGameDebug
```

| Preset | Output |
|--------|--------|
| **debug** | `cmake-build-debug/` — `AfireInterop`, `AfireScriptHost`, bindings (Release), HelloCsGame Debug via target |
| **interop-only** | `cmake-build-interop/` — `AfireInterop` only (no host) |

**CLion:** open this folder; profile **debug** is enabled via `.idea/cmake.xml` (same `cmake-build-debug/` tree). Build target `AfireScriptHost` (or the default all targets).

Interop-only:

```bash
cmake --preset interop-only
cmake --build cmake-build-interop --target AfireInterop
```

## Samples (this repo)

| Sample | Role |
|--------|------|
| `scripting/samples/HelloCsGame` | Minimal attach + sound |
| `scripting/samples/PlatformerCsGame` | Platformer-scope reference (physics → gameplay slice → interact → lit submit) |

Full shell-demo ports and the Kenney ARPG live in sibling **[afire-template](https://github.com/hoihky/AfireGame-template)** `C#/` (catalog: `C#/DEMO_CATALOG.md`). Those games are class libraries loaded by **AfireScriptHost** — same entry pattern as HelloCsGame (`GameBootstrap.Factory` + `GameEntry.Initialize`).

**Audio:** use `IEngineContext.TrySetBackgroundMusic` / `ClearBackgroundMusic` (no managed `SoundEngine`). BGM requires native `SoundEngine::Startup` before `OnAttach` (Afire `Engine::Run` order). **Arcade atlases:** interop exposes `register_*` texture helpers used by template demos.

## Run HelloCsGame

Working directory must be the **engine** tree (`AFIRE_ENGINE_ROOT`) so `assets/` resolve.

```bash
cmake --build cmake-build-debug --target AfireRunHelloCsGameDebug
```

Or manually:

```bash
./tools/run-afire-script-host.sh cmake-build-debug Debug
```

## Regenerate C# API

After changing **`component-script-catalog.json`**, engine component headers, or `AfireInterop.h`:

```bash
export AFIRE_ENGINE_ROOT=/path/to/afire
./tools/generate-csharp-bindings.sh
```

See **`scripting/bindings/COMPONENT_SCRIPT_CATALOG.md`** and **`docs/PATHS_AND_PRIVACY.md`** before pushing.

**AI-native authoring** (optional; games stay code-first): [`docs/AI_NATIVE.md`](docs/AI_NATIVE.md).

## Debugging C# (HelloCsGame)

Games are **class libraries** loaded by native **AfireScriptHost** (CoreCLR via hostfxr). Breakpoints live in your `.cs` files; the debugger attaches to **AfireScriptHost**.

### Quick run (no IDE)

```bash
cmake --preset debug
cmake --build cmake-build-debug --target AfireRunHelloCsGameDebug
```

### VS Code / Cursor

1. Open the **afire-sharp** folder.
2. Set **`AFIRE_ENGINE_ROOT`** when prompted (default `../afire`).
3. **Run and Debug** → **AfireScriptHost (HelloCsGame Debug)** — builds host + Debug HelloCsGame, launches under LLDB (native).
4. For **C# breakpoints**: start the host (step 3 or `AfireRunHelloCsGameDebug`), then **Attach .NET to AfireScriptHost**.

Requires **C# Dev Kit** (or C# extension) for the attach configuration.

If your build directory is not `build/` (e.g. CLion `cmake-build-debug`), edit `.vscode/launch.json` paths or run:

```bash
./tools/run-afire-script-host.sh cmake-build-debug Debug
```

### JetBrains Rider

1. Open `scripting/samples/HelloCsGame/HelloCsGame.csproj` (or the repo root).
2. **Native** run configuration: executable `build/native/AfireScriptHost`, program arguments = Debug `HelloCsGame.runtimeconfig.json` and `.dll`, working directory = `AFIRE_ENGINE_ROOT`, environment `DYLD_LIBRARY_PATH=build/native`.
3. Enable managed debugging on the same session.

### CLion

1. Load CMake preset **debug** (`AFIRE_SHARP_BUILD_SCRIPT_HOST=ON`).
2. Build target **AfireRunHelloCsGameDebug** (custom target), or use run config **AfireRunHelloCsGameDebug** under `.run/`.
3. Set env **`AFIRE_ENGINE_ROOT`** to your engine checkout.

For C# stepping, attach a .NET debugger to `AfireScriptHost` while the game is running.

### Custom game DLL

Build your library (same pattern as HelloCsGame: `GameBootstrap.Factory`, `GameEntry.Initialize`). Pass paths to the host:

```bash
./tools/run-afire-script-host.sh build Debug \
  /path/to/YourGame.runtimeconfig.json \
  /path/to/YourGame.dll \
  YourAsm.YourEntry, YourAsm \
  Initialize
```

(Extra args are forwarded to `AfireScriptHost`.)

## Documentation

Introduction page (same style as the Afire engine): **[docs/index.html](docs/index.html)** — EN / [简体](docs/index.zh-Hans.html) / [繁體](docs/index.zh-Hant.html). Open locally or publish via GitHub Pages.

## Paths and privacy

Do not commit `build/`, `bin/`, or `obj/` (machine-specific absolute paths). See **[docs/PATHS_AND_PRIVACY.md](docs/PATHS_AND_PRIVACY.md)**.

## Layout

| Path | Role |
|------|------|
| `native/include/afire/scripting/` | Public C ABI headers |
| `native/src/afire/scripting/` | Interop + host implementation |
| `scripting/bindings/` | C# projects + generator |
| `scripting/samples/HelloCsGame/` | Sample managed game |
| `CMakePresets.json` | `debug` / `interop-only` |
| `.vscode/` | Launch + build tasks |
| `tools/run-afire-script-host.sh` | Host launcher (Debug/Release, `AFIRE_ENGINE_ROOT`) |

## CMake targets

| Target | Purpose |
|--------|---------|
| `AfireInterop` | Shared interop library |
| `AfireBindingsBuild` | Release build of Afire.Bindings + Afire.Scripting |
| `AfireHelloCsGameDebug` | Debug build of HelloCsGame |
| `AfireScriptHost` | CoreCLR + engine executable |
| `AfireRunHelloCsGameDebug` | Build + run sample (Debug) |

## License

AfireSharp is licensed under the [MIT License](LICENSE) with the [Commons Clause](https://commonsclause.com) restriction, which prohibits selling the software itself (same terms as the Afire C++ engine).

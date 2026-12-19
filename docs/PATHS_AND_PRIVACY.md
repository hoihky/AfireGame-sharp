# Paths and privacy (contributors)

## Do not commit

| Artifact | Why |
|----------|-----|
| `build/`, `native/build/`, `cmake-build-debug/`, `_deps/` | CMake outputs embed **absolute paths** to this machine |
| `**/bin/`, `**/obj/` | MSBuild / NuGet files contain **home directory** paths (`~/.nuget`) |
| `.env`, keys, `credentials.json` | Secrets |

All of the above are listed in **`.gitignore`**.

## Engine sibling checkout

Use a **sibling** directory layout (`../afire` next to this repo) or export **`AFIRE_ENGINE_ROOT=/path/to/afire`** — never hardcode a developer home path in commits. Scene-submit refactor + C# sync: afire repo `docs/CSHARP_SCENE_SUBMIT_SYNC.md`.

## Source and scripts (OK)

- **CMake / presets** use `${sourceDir}`, `AFIRE_ENGINE_ROOT`, `CMAKE_BINARY_DIR` — no hardcoded user paths.
- **Shell / Python tools** resolve roots from `$(dirname "$0")` or `AFIRE_ENGINE_ROOT` / `AFIRE_SHARP_ROOT` env vars.
- **CLion** shared run configs under `.idea/runConfigurations/` use `$PROJECT_DIR$` and `tools/clion-run-hello-cs-game-debug.sh` (not absolute paths).
- **VS Code** uses `${workspaceFolder}` and a prompt for `AFIRE_ENGINE_ROOT` (default `../afire`).

## Before pushing

```bash
./tools/check-paths-privacy.sh
git status   # ensure no build/, bin/, obj/, compile_commands.json
```

Optional manual scan:

```bash
git grep -E '/Users/|/home/|\\\\Users\\\\' -- ':!build' ':!cmake-build-*' ':!**/obj/**' ':!**/bin/**'
```

If you accidentally committed build artifacts, remove them from the index (`git rm -r --cached …`) and rotate any exposed secrets.

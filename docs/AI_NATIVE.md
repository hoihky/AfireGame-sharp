# AI-native authoring (pointer)

C# bindings and ScriptHost remain **code-first game APIs**. AI asset generation is owned by the **afire** engine Agent; this repo stays additive for runtime consumption.

| Doc | Location |
|-----|----------|
| Architecture | [`../afire/docs/AFIRE_AGENT_ARCHITECTURE.md`](../../afire/docs/AFIRE_AGENT_ARCHITECTURE.md) |
| Phased plan | [`../afire/docs/AFIRE_AI_NATIVE_PLAN.md`](../../afire/docs/AFIRE_AI_NATIVE_PLAN.md) |
| Progress | [`../afire/docs/AFIRE_AI_NATIVE_PROGRESS.md`](../../afire/docs/AFIRE_AI_NATIVE_PROGRESS.md) |

## Guarantees

- **No Agent / Studio / LLM required** to build or run C# games via `AfireScriptHost`.
- Generated assets are normal files under `assets/` — load them like any hand-authored glTF/texture/VFX.
- Editor/AI ABIs will not be merged into game-facing `AfireInterop` without an explicit, additive design pass.

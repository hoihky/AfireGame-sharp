# C# script API (afire-sharp)

This document maps the **Afire C++ engine API** to **Afire.Bindings** / **Afire.Scripting**, notes coverage gaps for demo ports, and describes the **object-oriented facet layout** (SOLID-friendly, minimal static surface).

## Recommended entry points

| C++ concept | C# type | Notes |
|-------------|---------|--------|
| `Afire::Game` | `Afire.Bindings.Game` / `Afire.Scripting.AfireGame` | Override lifecycle hooks |
| `Afire::IEngineContext` | `IEngineContext` | Input, scene, window |
| `Afire::Scene` | `Scene` | `GetWorld()` |
| `Afire::GameWorld` | `GameWorld` | Use **facets** below (preferred; mirrors C++ `Entities()` / `Simulation()` / …) |
| `Afire::WorldRendering` | `world.Rendering` | **Blessed** `SubmitLit` / `SubmitLitWithCamera` / `FillLit` |
| `Afire::LitSceneSubmitOptions` | `LitSceneSubmitOptions` | Fluent `With*` helpers; `UseSceneFrustumCulling` for spatial cull |
| `Afire::ScenePartitionKind` | `ScenePartitionKind` | On `SceneSpatialPolicyComponent.Partition` |
| `Afire::AiSubsystem` | `WorldSimulation.RunAi` | Full frame via `AiSubsystem::RunFrame` in native |
| `Afire::NavSubsystem` | `WorldSimulation.ProcessGridNav2D` | Explicit grid-nav pump when not using full `RunAi` |
| `Afire::WorldGameplay` | `world.Gameplay` | `InteractPress` / `AfterPhysics2D` |
| `WorldSimulation::RunGameplaySlice` | `world.Simulation.RunGameplaySlice` | Call after `Physics.Simulate2D` |
| `Afire::SoundSubsystem` | `WorldSimulation.ProcessAudio` | `SoundSubsystem::ProcessFrame` in native |
| `Afire::GameObject` | `GameObject` | Hierarchy + `Add*` / `Get*` components |
| Components | `Afire.Bindings.Components.*` | ~120+ FromInterop mirrors; `ComponentKind` has **142** values (incl. `Unknown`) |

### GameWorld facets (instance API)

Prefer facet properties over flat `GameWorld` methods and static helpers:

```csharp
GameWorld world = context.TryGetScene()!.GetWorld();

world.Entities.Create("Player");
world.Entities.SetParent(child, parent);
world.Entities.FindWithTag("Enemy", includeInactive: false);
world.Assets.LoadGltf(path);
world.Assets.Pump();
world.Physics.Simulate2D(timing, physicsSettings); // 2D games
world.Simulation.RunGameplaySlice();               // after 2D physics
world.Gameplay.InteractIfPressed2D(player, input.IsKeyPressedThisFrame(69)); // E
world.Simulation.ProcessGridNav2D(timing.DeltaTimeSeconds); // optional; also inside RunAi
world.Physics.Simulate3D(timing);
world.Physics.Layers.DefaultQueryFilter();
world.Simulation.RunDefaultSlice(timing, context); // or UpdateGameObjects + ProcessVfx + ProcessAudio
world.Rendering.SubmitLit(context, viewProj, ...);
world.RenderLayers.Register("Foreground", 100);
world.Query.CollectWithTag("Pickup", buffer);
world.Entities.Query.CollectFresh(pickups, GameObjectQueryFilter.WithTag("Pickup"));
var all = world.Query.Query(GameObjectQueryFilter.WithComponent(AfireComponentKind.Mesh));
world.Scenes.BeginLoadAsync("levels/hub.afirescene");
world.Scenes.Pump();
player.EmitSignal(SignalId.UserSignal(0));

var listener = goalTrigger.GetOrAddScriptSignalListener();
listener.ListenSignal = SignalId.Physics2DTriggerEnter;
listener.SetCallback((owner, id, payload) =>
{
    var other = payload.TryGetObjectFromPointer();
});
```

| Facet | Mirrors C++ |
|-------|-------------|
| `Entities` | Create/destroy/find/reparent, immediate destroy |
| `Assets` | Load/register GLTF & textures, pump, readiness (`WorldAssets` / C++ `world.Assets()`) |
| `Physics` | 2D/3D step, character controllers, overlap queries, layer masks |
| `Simulation` | `UpdateGameObjects`, VFX, sound, AI, `RunGameplaySlice`, `ProcessGridNav2D` |
| `Gameplay` | `InteractPress` / `InteractIfPressed2D` / `AfterPhysics2D` |
| `Rendering` | Standard-lit submit / param fill |
| `RenderLayers` | `RenderLayerRegistry` |
| `Query` | `WorldQuery`: `CollectWithTag`, `CollectWithComponent`, `Collect(filter, span)`, `Query(filter)`, `FindWithTag` / `FindByName` |
| `Scenes` | `SceneManager` load/unload, spawn points, prefabs |

`AfireGame` exposes the same facets as `protected` members (`Entities`, `Assets`, …).

### Signals

| C++ | C# |
|-----|-----|
| `GameObject::EmitSignal` | `gameObject.EmitSignal(SignalId, …)` |
| `GameComponent::OnSignal` | `gameObject.GetOrAddScriptSignalListener().SetCallback(...)` |
| `SignalId` / `UserBase + n` | `SignalId` enum / `GameObject.UserSignal(offset)` |

### Deprecated static helpers

These remain for compatibility but are marked `[Obsolete]`:

- `AfireMath.Mul` → `Matrix4.Multiply` / `operator *`
- `CollisionFilter2D.*` → `world.Physics.Layers.*`
- `RenderLayer.*` → `world.RenderLayers.*`
- `GameWorld.LoadGltf` / `LoadTexture` / `AssetCache` → `world.Assets.*`
- `SceneSubmit.StandardLit` → `world.Rendering.SubmitLit` or `StandardLitSceneSubmit`

## Reusable gameplay library (`Afire.Scripting.Gameplay`)

| Type | Purpose |
|------|---------|
| `GameplayVectorMath` | Instance math (look-at, quats, wrap angle) — inject or use `Default` |
| `CharacterCameraRig` | Third/first-person camera + WASD walk (port of C++ rig) |
| `ICharacterMovementBounds` | Optional room clamp (implement in your game, e.g. dungeon bounds) |
| `InputKeyCodes` | GLFW key constants |

## Native interop added (non-component)

Recent `AfireInterop` exports aligned with `GameWorld.hpp`:

- `FindGameObjectWithTag` (with `includeInactive`)
- `FindGameObjectByName`
- `SetParent` (world-level)
- `DestroyGameObjectImmediate`
- `Assets.Pump`, `Assets.IsGltfReady`, `Assets.IsSkinnedGltfReady`, `Assets.PendingLoadCount` (C ABI: `afire_world_pump_assets`, …)
- `QueryCollectByTag`
- `afire_world_run_gameplay_slice` / `afire_world_gameplay_*` / `afire_world_process_grid_nav_2d`

Regenerate after editing `AfireInterop.h` / the catalog:

```bash
AFIRE_ENGINE_ROOT=../afire ./tools/generate-csharp-bindings.sh
```

## Milestone done bar (Platformer-scope C# API)

| Done | Notes |
|------|--------|
| `world.Gameplay` + `Simulation.RunGameplaySlice` | Interact press + post-physics flush |
| `Simulation.ProcessGridNav2D` | Explicit nav pump (also inside `RunAi`) |
| Primary-demo catalog coverage | Platformer2D kinds present; `Pickup.ResetForRespawn` added |
| Binding regen hygiene | ClangSharp + companion P/Invoke |
| Reference sample | `scripting/samples/PlatformerCsGame` on `AfireScriptHost` |

## Explicitly out of this milestone

| Deferred | Status |
|----------|--------|
| AfireForge / editor / ImGui interop | C++ / docs only |
| `OnGltfReady`-style async callbacks | Keep `Assets.Pump` + `Is*Ready` |
| Full 3D physics query parity | Beyond Platformer sample needs |
| `GameFlowCoordinator` / save snapshot ABI | No C API yet |

## Remaining gaps (later)

| Area | C++ examples | Status |
|------|----------------|--------|
| **SceneManager** | additive load, prefabs | `world.Scenes` facet |
| **Signals** | `OnSignal` on components | `ScriptSignalListenerComponent` + `SetCallback` |
| **Game flow / save** | `GameFlowCoordinator`, `GameSave` | Deferred (above) |
| **Async asset callbacks** | `OnGltfReady`, `RequestGltf` | Deferred (above) |
| **Editor / ImGui / Forge** | panels, `IImGuiLayer` | Deferred |
| **Physics 3D queries** | raycast/overlap (non-character) | Limited |
| **`Function<>` listeners** | inventory / contact handlers | Use **`SignalId`** |
| **Subsystems as objects** | `PhysicsSubsystem` instance | Facet methods only |

Component mirrors are the strongest layer (~118 types, ~1300+ `afire_*` symbols).

## Lit scene submit (C++ refactor parity)

```csharp
var opts = LitSceneSubmitOptions.Default3D
    .WithDirectionalLight(
        new Vector3 { X = 0.35f, Y = 0.92f, Z = 0.18f },
        new Vector3 { X = 1f, Y = 0.97f, Z = 0.9f },
        0.92f)
    .WithSceneFrustumCulling(true)
    .WithSpriteSortMode(AfireSpriteSortMode.AfireSpriteSortMode_SortOrderThenWorldY);

// Spatial policy on a GameObject (Octree → native OctTree):
worldObject.GetOrAddSceneSpatialPolicy()!.Partition = ScenePartitionKind.Octree;

world.Rendering.SubmitLitWithCamera(context, opts);

// Or explicit matrices:
world.Rendering.SubmitLit(context, viewProjection, cameraPos, opts);
```

Engine doc: [LIT_RENDER_API](https://github.com/hoihky/AfireGame/blob/main/docs/LIT_RENDER_API.md). `LitScene.Builder` and `SubmitStandardLit*` names remain for compatibility.

**`Vector3`:** generated bindings expose `X` / `Y` / `Z` properties only — use object initializers in options and lighting helpers, not a three-float constructor.

**Paths / privacy:** set `AFIRE_ENGINE_ROOT` to your engine checkout; run `./tools/check-paths-privacy.sh` before push ([PATHS_AND_PRIVACY.md](PATHS_AND_PRIVACY.md)). Engine factoring log: [SCENE_SUBMIT_AND_SPATIAL_REFACTOR](https://github.com/hoihky/AfireGame/blob/main/docs/SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md).

## Porting checklist (C++ demo → C#)

1. Rebuild **afire-sharp** `AfireInterop` + `Afire.Bindings` after pulling binding changes.
2. Subclass `AfireGame`; use `World` facets in `OnAttach` / `OnUpdate` / `OnRender`.
3. Map C++ `GameWorld::` calls to the matching facet (table above).
4. Map components via `gameObject.GetOrAdd*` / generated properties.
5. For shared camera/math, use `Afire.Scripting.Gameplay` instead of copying into the game project.
6. Run `binding-coverage.json` + `scan-cpp-component-api.py` when adding catalog entries for new component methods.

## See also

- [Component script catalog](../scripting/bindings/COMPONENT_SCRIPT_CATALOG.md)
- [Afire engine: bindings coverage](https://github.com/hoihky/AfireGame/blob/main/docs/BINDINGS_COVERAGE.md) (audit gaps)
- [AfireSharp docs site](index.html)

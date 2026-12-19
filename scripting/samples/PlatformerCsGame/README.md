# PlatformerCsGame

Playable C# port of AfireDemo **#6** (`Platformer2DDemo`). Level tables, physics, combat filters, and the frame order follow the C++ demo.

## Feature checklist vs `Platformer2DDemo`

| Feature | C++ #6 | This sample |
|---------|--------|-------------|
| 16 platforms + Kenney tiles | Yes | Same `kPlatforms` / tile numbers |
| One-way platforms (indices 5, 11) | Yes | Yes |
| Ice friction on platform 10 | Yes | Yes |
| Lava damage zone on platform 9 | Yes | Hazard query vs player hurtbox |
| Parallax sky, hills, mountains, clouds | Yes | Keys `afire/plat/bg_*` |
| Player move / jump / facing | Config | Same constants |
| Sprite anim FSM (idle / move / attack / hurt) | Yes | Horizontal abs vel X |
| Melee arc hitbox | Yes | Clip 2, weapon query vs enemy hurtbox |
| Player hurtbox + health + damageable | Yes | Box hurtbox, 100 HP, hurt iframe |
| Physics gravity −32 / max fall 46 | Yes | Yes |
| 16 gems + auto-collect + pickup VFX | Yes | Yes |
| 4 patrol enemies | Yes | `Config` spawn table, circle hurtbox r=0.68, 1 HP |
| Player and enemy bullet pools | Yes | Additive blend, `afire/plat/player_bullet` and `enemy_bullet` |
| Enemy shots + lava hurt the player | Yes | Polled from `Health.Current` (no OnHit callback) |
| Bullet and melee defeats | Yes | Polled from enemy `Health` |
| Fall damage and fall respawn | Yes | Y &lt; −8, 5 damage |
| Goal trigger → Victory + celebration | Yes | Yes |
| Camera2D + BoundedFollow + bounds + shake | Yes | Yes |
| Health HUD | Yes | Top-left text overlay (`HP`, gems, enemies) |
| Lit submit + scene time | Yes | Matched |

Script bindings have no projectile `OnHit` callback, so defeats and player hits are detected by reading `Health` after projectile `OnUpdate`. `PointLight2D` cannot be added through the script component factory, so the player torch from C++ is omitted. The player sprite uses directional Lambert lighting with the scene light.

## Controls

| Input | Action |
|-------|--------|
| A / D or ← / → | Move |
| W / Space | Jump (when grounded) |
| S / ↓ | Drop through one-way platforms |
| J | Attack (melee arc + player bullet) |
| Reach the flag pad | Victory |

J is GLFW key code **74** (`InputKeyCodes` has no J constant).

## Canonical frame loop

```text
hurt cooldown
→ input (move, jump, J attack)
→ Physics.Simulate2D
→ Simulation.RunGameplaySlice
→ fire player bullet + enemy squad tick (spawn shots)
→ Simulation.UpdateGameObjects          (projectile OnUpdate: move + damage)
→ bullet visual tick (age, tint, cull — no second OnUpdate)
→ poll player Health drop and enemy Health death
→ fall respawn, gem bob, goal, HUD
→ Simulation.ProcessVfx + ProcessAudio
→ Rendering.SubmitLitWithCamera
```

`UpdateGameObjects` runs once, before the visual bullet tick, so a shot spawned this frame moves and can hit before it is tinted. `base.OnUpdate` is not called on that path: it would run component `OnUpdate` a second time.

## Build & run

From **afire-sharp** (cwd for the host becomes the engine root automatically):

```bash
cmake --build cmake-build-debug --target AfireScriptHost -j8
dotnet build scripting/samples/PlatformerCsGame/PlatformerCsGame.csproj -c Debug

./tools/run-afire-script-host.sh build Debug \
  scripting/samples/PlatformerCsGame/bin/Debug/net8.0/PlatformerCsGame.runtimeconfig.json \
  scripting/samples/PlatformerCsGame/bin/Debug/net8.0/PlatformerCsGame.dll
```

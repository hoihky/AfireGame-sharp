#nullable enable

using Afire.Bindings;
using Afire.Bindings.Components;
using Afire.Scripting;
using Afire.Scripting.Gameplay;

namespace PlatformerCsGame;

/// <summary>
/// Playable C# port of C++ <c>Platformer2DDemo</c> (AfireDemo #6):
/// platforms, lava, parallax, player combat, enemies, bullets, gems, goal, camera, and HUD.
/// </summary>
public sealed class PlatformerGame : AfireGame
{
    private static readonly PhysicsWorld2DSettings PlatPhysics = new()
    {
        GravityY = Platformer2DConstants.PhysicsGravityY,
        MaxFallSpeed = Platformer2DConstants.PhysicsMaxFallSpeed,
        ResolveDynamicVsDynamic = false,
    };

    private static readonly Vector4 FullUv = new() { X = 0f, Y = 0f, Z = 1f, W = 1f };

    private readonly ExplosionFx _explosions = new();
    private readonly BulletPool _playerBullets = new();
    private readonly BulletPool _enemyBullets = new();
    private readonly EnemySquad _enemies = new();
    private readonly PlayerCombat _combat = new();
    private readonly HealthHud _healthHud = new();
    private readonly List<GameObject> _parallaxLayers = new();
    private readonly Vector2[] _gemBases = new Vector2[Platformer2DConstants.GemCount];
    private readonly GameObject?[] _gems = new GameObject?[Platformer2DConstants.GemCount];
    private readonly bool[] _gemAlive = new bool[Platformer2DConstants.GemCount];

    private GameObject? _player;
    private TransformComponent? _playerTr;
    private Rigidbody2DComponent? _playerRb;
    private CharacterController2DComponent? _controller;
    private Sprite2DCharacterAnimFsmComponent? _playerFsm;
    private HealthComponent? _playerHealth;
    private DamageableComponent? _playerDamageable;
    private GameStateComponent? _gameState;
    private GameObject? _goalGlow;
    private TransformComponent? _goalGlowTr;
    private TransformComponent? _goalFlagTr;
    private ScreenShakeComponent? _cameraShake;
    private float _playerBaseScaleX = Platformer2DConstants.PlayerHalfW * 2f;
    private float _playerBaseScaleY = Platformer2DConstants.PlayerHalfH * 2f;
    private bool _facingLeft;
    private bool _usingKenneyTiles;
    private bool _victoryCelebrated;
    private float _sceneTime;
    private float _goalPulse;
    private int _gemsCollected;
    private Vector3 _spawnPos;

    public override void OnAttach(IEngineContext context)
    {
        base.OnAttach(context);
        var world = World;
        if (world is null)
        {
            return;
        }

        context.GetInput().SetCursorCaptured(false);
        var textures = PlatformerInterop.RegisterDemoTextures(world);
        _usingKenneyTiles = textures.UsingKenneyTilesheet;
        var atlasColumns = Math.Max(1u, textures.PlayerAtlasColumns);
        var enemyColumns = Math.Max(1u, textures.EnemyAtlasColumns);
        _ = world.MountPlatformerUiFont();

        SpawnBackground(world);
        SpawnPlatforms(world);
        SpawnPlayer(world, atlasColumns);
        SpawnGems(world);

        var idleUv = world.ComputeUniformGridUv(enemyColumns, 1u, 0u);
        var attackUv = enemyColumns >= 2u
            ? world.ComputeUniformGridUv(enemyColumns, 1u, 1u)
            : idleUv;
        _enemies.Load(world, idleUv, attackUv);
        _playerBullets.Initialize(
            world,
            Platformer2DConstants.PlayerBulletTexture,
            Platformer2DConstants.MaxPlayerBullets,
            740,
            "PlatPlayerBullet");
        _enemyBullets.Initialize(
            world,
            Platformer2DConstants.EnemyBulletTexture,
            Platformer2DConstants.MaxEnemyBullets,
            760,
            "PlatEnemyBullet");
        _explosions.Initialize(world);

        _ = SpawnGoalAndFlow(world);
        var camera = SpawnCamera(world);
        WireParallax(camera);
        _healthHud.Initialize(world);

        _spawnPos = new Vector3
        {
            X = Platformer2DConstants.PlayerSpawnX,
            Y = Platformer2DConstants.PlayerSpawnY,
            Z = 0.04f,
        };
        RespawnPlayerAtSpawn(_spawnPos.Z);
    }

    public override void OnUpdate(FrameTiming timing, IEngineContext context)
    {
        var world = World;
        if (world is null || _player is null || _controller is null || _playerTr is null)
        {
            base.OnUpdate(timing, context);
            return;
        }

        var dt = timing.DeltaTimeSeconds;
        _sceneTime += dt;
        var input = context.GetInput();
        var gameplayActive = _gameState is null
                             || _gameState.IsState(AfireGameFlowState.AfireGameFlowState_Playing) != 0;
        var playerProfile = BulletProfile.Player();
        var enemyProfile = BulletProfile.Enemy();

        _combat.TickCooldown(dt, _playerDamageable);

        var attackPressed = false;
        if (gameplayActive)
        {
            float run = 0f;
            if (input.IsKeyDown(InputKeyCodes.A) || input.IsKeyDown(263))
            {
                run -= 1f;
            }

            if (input.IsKeyDown(InputKeyCodes.D) || input.IsKeyDown(262))
            {
                run += 1f;
            }

            attackPressed = input.IsKeyPressedThisFrame(Platformer2DConstants.KeyAttack);
            if (attackPressed)
            {
                _playerFsm?.RequestAttack();
            }

            if (MathF.Abs(run) > 0.5f)
            {
                _facingLeft = run < 0f;
            }

            _playerTr.SetScale(new Vector3
            {
                X = _facingLeft ? -_playerBaseScaleX : _playerBaseScaleX,
                Y = _playerBaseScaleY,
                Z = 1f,
            });

            _controller.MoveInputX = run;
            _controller.DropThroughOneWay =
                input.IsKeyDown(InputKeyCodes.S) || input.IsKeyDown(264) ? 1 : 0;

            var jumpPressed = (input.IsKeyPressedThisFrame(32) || input.IsKeyPressedThisFrame(InputKeyCodes.W))
                              && _controller.IsGrounded() != 0;
            if (jumpPressed)
            {
                var jumpPos = _playerTr.Translation;
                _controller.RequestJump();
                _explosions.SpawnJumpRing(
                    jumpPos.X,
                    jumpPos.Y - Platformer2DConstants.PlayerHalfH * 0.85f);
                PlayPresetSound(_player, ProceduralSoundPreset.Jump, 0.72f);
            }
        }
        else
        {
            _controller.MoveInputX = 0f;
            _controller.DropThroughOneWay = 0;
        }

        Physics.Simulate2D(timing, PlatPhysics);
        Simulation.RunGameplaySlice();

        var p = _playerTr.Translation;
        var healthBefore = _playerHealth?.Current ?? 0f;
        var fired = _combat.TryFireOnAttackPressed(
            attackPressed,
            p.X,
            p.Y,
            _facingLeft,
            _player,
            _playerBullets,
            playerProfile);
        if (fired)
        {
            var dirX = _facingLeft ? -1f : 1f;
            _explosions.SpawnMuzzleFlash(
                p.X + dirX * (Platformer2DConstants.PlayerHalfW * 0.85f),
                p.Y + Platformer2DConstants.PlayerHalfH * 0.12f);
            PlayPresetSound(_player, ProceduralSoundPreset.AttackSwing, 0.82f);
        }

        _enemies.Tick(dt, _sceneTime, p.X, p.Y, _enemyBullets, enemyProfile);
        _enemyBullets.NoteHitHealthSnapshot(_playerHealth?.Current);

        // Projectile OnUpdate (hits + motion) before the visual bullet pass. C++ did this inside BulletPool::Tick.
        // The default slice's second component update is intentionally not run; VFX and audio still pump below.
        Simulation.UpdateGameObjects(timing, context);
        _playerBullets.Tick(
            dt,
            Platformer2DConstants.BulletCullMinX,
            Platformer2DConstants.BulletCullMaxX,
            Platformer2DConstants.BulletCullMinY,
            Platformer2DConstants.BulletCullMaxY);
        _enemyBullets.Tick(
            dt,
            Platformer2DConstants.BulletCullMinX,
            Platformer2DConstants.BulletCullMaxX,
            Platformer2DConstants.BulletCullMinY,
            Platformer2DConstants.BulletCullMaxY);

        var healthNow = _playerHealth?.Current ?? healthBefore;
        var snapshotDrop = _enemyBullets.ObservedHealthDrop(healthNow);
        if (_playerHealth is not null && (healthNow < healthBefore || snapshotDrop))
        {
            _combat.OnPlayerDamaged(_playerFsm);
            _explosions.SpawnPlayerHurt(p.X, p.Y);
            _cameraShake?.AddImpulse(new Vector2 { X = 0.16f, Y = 0.10f }, 0.22f, 30f);
            PlayPresetSound(_player, ProceduralSoundPreset.Hurt, 0.9f);
        }

        if (_controller.IsGrounded() != 0 && _controller.IsWasGroundedLastFrame() == 0)
        {
            var landingVelY = _playerRb?.Velocity.Y ?? 0f;
            if (landingVelY < -2.5f)
            {
                var landPreset = landingVelY < -7f
                    ? ProceduralSoundPreset.LandHard
                    : ProceduralSoundPreset.LandSoft;
                PlayPresetSound(_player, landPreset, 0.55f);
                _explosions.SpawnLandDust(p.X, p.Y - Platformer2DConstants.PlayerHalfH);
            }
        }

        if (_playerHealth is not null && _playerHealth.IsAlive() == 0)
        {
            _playerHealth.ResetToFull();
            RespawnPlayerAtSpawn(p.Z);
            _combat.ClearIncoming(_enemyBullets);
            _gameState?.RequestState(AfireGameFlowState.AfireGameFlowState_Playing);
            _goalGlow?.SetActive(false);
            _victoryCelebrated = false;
        }

        if (p.Y < Platformer2DConstants.FallRespawnY)
        {
            _combat.ClearIncoming(_enemyBullets);
            if (_playerDamageable is not null)
            {
                _ = PlatformerInterop.ApplyDamage(
                    _playerDamageable,
                    Platformer2DConstants.FallDamage,
                    null);
                if (_playerHealth is not null && _playerHealth.IsAlive() == 0)
                {
                    _playerHealth.ResetToFull();
                }
            }

            RespawnPlayerAtSpawn(p.Z);
            _gameState?.RequestState(AfireGameFlowState.AfireGameFlowState_Playing);
            _goalGlow?.SetActive(false);
            _victoryCelebrated = false;
        }

        var defeatedBefore = _enemies.DefeatedCount;
        _enemies.DefeatDead(world, _explosions);
        if (_enemies.DefeatedCount > defeatedBefore)
        {
            PlayPresetSound(_player, ProceduralSoundPreset.ExplosionPop, 0.92f);
        }

        _enemies.FlushPendingDestroys(world);
        RefreshGems(world);

        var victory = _gameState?.IsState(AfireGameFlowState.AfireGameFlowState_Victory) != 0;
        if (victory && !_victoryCelebrated)
        {
            _victoryCelebrated = true;
            _goalGlow?.SetActive(true);
            _explosions.SpawnGoalCelebration(
                Platformer2DConstants.GoalCenterX,
                Platformer2DConstants.GoalCenterY);
            PlayPresetSound(_player, ProceduralSoundPreset.VictoryFanfare, 0.95f);
            _cameraShake?.AddImpulse(new Vector2 { X = 0.22f, Y = 0.14f }, 0.35f, 26f);
        }

        UpdateGoalPresentation(dt, victory);
        _healthHud.Sync(
            context,
            _playerHealth?.Current ?? 0f,
            _playerHealth?.Maximum ?? Platformer2DConstants.PlayerMaxHealth,
            _gemsCollected,
            Platformer2DConstants.GemCount,
            _enemies.DefeatedCount,
            _enemies.TotalCount,
            victory);

        Simulation.ProcessVfx();
        Simulation.ProcessAudio(context);
    }

    public override void OnRender(IRenderFrame frame, IEngineContext context)
    {
        _ = frame;
        if (World is null)
        {
            return;
        }

        var lightDir = Normalize(new Vector3 { X = 0.62f, Y = 0.48f, Z = 0.62f });
        var opts = LitSceneSubmitOptions.Default3D
            .WithAmbient(new Vector3 { X = 0.22f, Y = 0.28f, Z = 0.38f })
            .WithDirectionalLight(
                lightDir,
                new Vector3 { X = 1f, Y = 0.94f, Z = 0.88f },
                1.05f)
            .WithParticles(true, default, default)
            .WithSceneTime(_sceneTime)
            .WithSpriteSortMode(AfireSpriteSortMode.AfireSpriteSortMode_SortOrderThenWorldY);

        _ = World.Rendering.SubmitLitWithCamera(context, opts);
    }

    private void SpawnBackground(GameWorld world)
    {
        var anchorX = Platformer2DConstants.BackgroundAnchorX;
        SpawnParallaxLayer(
            world,
            "PlatBgSky",
            Platformer2DConstants.BackgroundSky,
            anchorX,
            4.2f,
            -0.45f,
            120f,
            22f,
            new Vector4 { X = 1f, Y = 1f, Z = 1f, W = 1f },
            1,
            0.04f);
        SpawnParallaxLayer(
            world,
            "PlatBgMountains",
            Platformer2DConstants.BackgroundMountains,
            anchorX,
            1.35f,
            -0.35f,
            92f,
            10.5f,
            new Vector4 { X = 0.88f, Y = 0.90f, Z = 0.98f, W = 0.92f },
            2,
            0.18f);
        SpawnParallaxLayer(
            world,
            "PlatBgHills",
            Platformer2DConstants.BackgroundHills,
            anchorX,
            0.55f,
            -0.25f,
            88f,
            8.5f,
            new Vector4 { X = 0.72f, Y = 0.95f, Z = 0.78f, W = 0.95f },
            3,
            0.32f);

        var cloudA = SpawnParallaxLayer(
            world,
            "PlatBgCloudA",
            Platformer2DConstants.BackgroundCloud,
            6f,
            6.8f,
            -0.15f,
            7.5f,
            3.2f,
            new Vector4 { X = 1f, Y = 1f, Z = 1f, W = 0.82f },
            4,
            0.12f);
        SetCloudDrift(cloudA, 0.35f, 0.22f, 0f);

        var cloudB = SpawnParallaxLayer(
            world,
            "PlatBgCloudB",
            Platformer2DConstants.BackgroundCloud,
            34f,
            7.4f,
            -0.14f,
            9f,
            3.8f,
            new Vector4 { X = 1f, Y = 1f, Z = 1f, W = 0.74f },
            5,
            0.10f);
        SetCloudDrift(cloudB, 0.45f, 0.17f, 1.4f);
    }

    private GameObject SpawnParallaxLayer(
        GameWorld world,
        string name,
        string textureKey,
        float x,
        float y,
        float z,
        float sx,
        float sy,
        Vector4 tint,
        int sort,
        float factorX)
    {
        var go = world.CreateGameObject(name);
        var tr = go.GetOrAddTransform();
        tr.Translation = new Vector3 { X = x, Y = y, Z = z };
        tr.SetScale(new Vector3 { X = sx, Y = sy, Z = 1f });
        _ = go.AddSprite(textureKey, tint, FullUv, sort);
        var parallax = go.GetOrAddParallaxLayer();
        if (parallax is not null)
        {
            parallax.FactorX = factorX;
        }

        _parallaxLayers.Add(go);
        return go;
    }

    private static void SetCloudDrift(GameObject cloud, float amplitude, float frequencyHz, float phase)
    {
        var blend = cloud.GetOrAddBlendMode();
        if (blend is not null)
        {
            blend.Mode = Platformer2DConstants.BlendModeAlphaOver;
        }

        var parallax = cloud.GetOrAddParallaxLayer();
        if (parallax is null)
        {
            return;
        }

        parallax.SetDriftMode(AfireParallaxDriftMode.AfireParallaxDriftMode_SineHorizontal);
        parallax.SetDriftAmplitude(amplitude);
        parallax.SetDriftFrequencyHz(frequencyHz);
        parallax.SetDriftPhase(phase);
    }

    private void WireParallax(GameObject camera)
    {
        var anchor = new Vector3 { X = Platformer2DConstants.BackgroundAnchorX, Y = 0f, Z = 0f };
        foreach (var layer in _parallaxLayers)
        {
            var parallax = layer.GetOrAddParallaxLayer();
            if (parallax is null)
            {
                continue;
            }

            parallax.SetCameraReference(camera);
            parallax.AnchorWorld = anchor;
        }
    }

    private void SpawnPlatforms(GameWorld world)
    {
        var oneWays = Platformer2DConstants.OneWayPlatformIndices;
        for (var i = 0; i < Platformer2DConstants.PlatformCount; i++)
        {
            var x0 = Platformer2DConstants.Platforms[i, 0];
            var y0 = Platformer2DConstants.Platforms[i, 1];
            var x1 = Platformer2DConstants.Platforms[i, 2];
            var y1 = Platformer2DConstants.Platforms[i, 3];
            var cx = (x0 + x1) * 0.5f;
            var cy = (y0 + y1) * 0.5f;
            var sx = MathF.Abs(x1 - x0);
            var sy = MathF.Abs(y1 - y0);

            var go = world.CreateGameObject($"Plat_{i}");
            var tr = go.GetOrAddTransform();
            tr.Translation = new Vector3 { X = cx, Y = cy, Z = 0.01f + 0.001f * i };
            tr.SetScale(new Vector3 { X = sx, Y = sy, Z = 1f });

            var tint = i == 9
                ? new Vector4 { X = 1f, Y = 0.52f, Z = 0.22f, W = 1f }
                : new Vector4 { X = 0.95f, Y = 0.92f, Z = 0.88f, W = 1f };
            var uv = _usingKenneyTiles
                ? GameWorld.KenneyPlatformerTileUv(Platformer2DConstants.PlatformTileNumbers[i])
                : FullUv;
            _ = go.AddSprite(Platformer2DTextureKeys.Tiles, tint, uv, sortOrder: 40 + i);
            _ = go.AddBoxCollider2D(new Vector2 { X = 0.5f, Y = 0.5f });

            if (i == 10)
            {
                var material = go.GetOrAddPhysicsMaterial2D();
                if (material is not null)
                {
                    material.DynamicFriction = 0.08f;
                    material.Restitution = 0.05f;
                }
            }

            if (Array.IndexOf(oneWays, i) >= 0)
            {
                _ = go.GetOrAddOneWayPlatform2D();
            }

            if (i == 9)
            {
                SpawnLava(world, go, sx, sy);
            }
        }
    }

    private static void SpawnLava(GameWorld world, GameObject platform, float sx, float sy)
    {
        var lava = world.CreateGameObject("PlatLavaZone");
        _ = lava.SetParent(platform);
        var lavaTr = lava.GetOrAddTransform();
        lavaTr.Translation = new Vector3 { X = 0f, Y = sy * 0.48f, Z = 0.025f };
        lavaTr.SetScale(new Vector3 { X = 1f, Y = 1f, Z = 1f });

        var zone = lava.GetOrAddDamageZone2D();
        if (zone is null)
        {
            return;
        }

        zone.Shape = Platformer2DConstants.DamageZoneShapeBox;
        zone.HalfExtents = new Vector2 { X = sx * 0.46f, Y = 0.22f };
        zone.DamagePerSecond = Platformer2DConstants.LavaDamagePerSecond;
        zone.SetTargetFilter(new PhysicsQueryFilter2D
        {
            QueryCategoryBits = Platformer2DConstants.HazardQueryBits,
            QueryMaskBits = Platformer2DConstants.PlayerHurtboxBits,
            HitSolids = false,
            HitTriggers = true,
        });
    }

    private void SpawnPlayer(GameWorld world, uint atlasColumns)
    {
        var player = world.CreateGameObject("Player");
        player.SetName("Player");
        player.SetTag("Player");
        _player = player;

        var tr = player.GetOrAddTransform();
        _playerTr = tr;
        tr.Translation = new Vector3
        {
            X = Platformer2DConstants.PlayerSpawnX,
            Y = Platformer2DConstants.PlayerSpawnY,
            Z = 0.04f,
        };
        tr.SetScale(new Vector3
        {
            X = _playerBaseScaleX,
            Y = _playerBaseScaleY,
            Z = 1f,
        });

        _playerFsm = player.GetOrAddSprite2DCharacterAnimFsm();
        var uv = world.ComputeUniformGridUv(atlasColumns, Platformer2DConstants.PlayerAtlasRows, 0u);
        _ = player.AddSprite(
            Platformer2DTextureKeys.PlayerAtlas,
            new Vector4 { X = 1.02f, Y = 0.98f, Z = 0.94f, W = 1f },
            uv,
            sortOrder: 500);

        var lit = player.GetOrAddSpriteLighting2D();
        if (lit is not null)
        {
            lit.Mode = Platformer2DConstants.SpriteLightDirectionalLambert;
        }

        var anim = player.GetOrAddSpriteAnimator();
        if (anim is not null)
        {
            anim.SetUniformGrid(atlasColumns, Platformer2DConstants.PlayerAtlasRows);
            anim.AddClipFrames(0, 1, 1f, true);
            anim.AddClipFrames(1, 2, 10f, true);
            anim.AddClipFrames(1, 1, 18f, false);
            anim.AddClipFrames(2, 1, 14f, false);
            anim.ClipIndex = 0;
        }

        _playerFsm?.SetLocomotionClips(0, 1);
        _playerFsm?.SetCombatClips(2, 3);
        _playerFsm?.SetLocomotionSource(
            AfireSprite2DAnimLocomotionSource.AfireSprite2DAnimLocomotionSource_HorizontalAbsVelX);
        _playerFsm?.SetMoveSpeedThreshold(Platformer2DConstants.MoveSpeedThreshold);

        _ = player.AddBoxCollider2D(new Vector2 { X = 0.5f, Y = 0.5f });
        _playerRb = player.AddRigidbody2D(AfireRigidbodyBodyType2D.AfireRigidbodyBodyType2D_Dynamic, gravityScale: 1f);
        _controller = player.GetOrAddCharacterController2D();
        if (_controller is not null)
        {
            _controller.MoveSpeed = Platformer2DConstants.PlayerMoveSpeed;
            _controller.JumpSpeed = Platformer2DConstants.PlayerJumpSpeed;
        }

        var melee = player.GetOrAddAnimationHitbox2D();
        if (melee is not null)
        {
            melee.SetClipIndex(2);
            melee.SetStartLocalFrame(0);
            melee.SetEndLocalFrame(0);
            melee.Shape = Platformer2DConstants.HitboxShapeArc;
            melee.SetRadius(Platformer2DConstants.MeleeHitRadius);
            melee.SetArcHalfAngleRadians(Platformer2DConstants.MeleeArcHalfAngleRadians);
            var meleeOffset = new Vector2 { X = Platformer2DConstants.PlayerHalfW * 0.95f, Y = 0f };
            melee.SetLocalOffset(meleeOffset);
            melee.SetDamagePerHit(1f);
            melee.SetTargetFilter(new PhysicsQueryFilter2D
            {
                QueryCategoryBits = Platformer2DConstants.WeaponQueryBits,
                QueryMaskBits = Platformer2DConstants.EnemyHurtboxBits,
                HitSolids = false,
                HitTriggers = true,
            });
        }

        _playerHealth = player.GetOrAddHealth();
        if (_playerHealth is not null)
        {
            _playerHealth.Maximum = Platformer2DConstants.PlayerMaxHealth;
            _playerHealth.ResetToFull();
        }

        _playerDamageable = player.GetOrAddDamageable();

        var hurtGo = world.CreateGameObject("PlayerHurtbox");
        _ = hurtGo.SetParent(player);
        _ = hurtGo.GetOrAddTransform();
        var hurt = hurtGo.GetOrAddHurtbox2D();
        if (hurt is not null)
        {
            hurt.Shape = Platformer2DConstants.HurtboxShapeBox;
            hurt.HalfExtents = new Vector2
            {
                X = Platformer2DConstants.PlayerHalfW,
                Y = Platformer2DConstants.PlayerHalfH,
            };
            hurt.SetCategoryBits(Platformer2DConstants.PlayerHurtboxBits);
            hurt.SetMaskBits(Platformer2DConstants.AllLayersMask);
        }

        _ = hurtGo.AddRigidbody2D(AfireRigidbodyBodyType2D.AfireRigidbodyBodyType2D_Static, 0f);
        _ = player.GetOrAddSoundCue();
    }

    private void SpawnGems(GameWorld world)
    {
        for (var i = 0; i < Platformer2DConstants.GemCount; i++)
        {
            var x = Platformer2DConstants.GemSpawns[i, 0];
            var y = Platformer2DConstants.GemSpawns[i, 1];
            _gemBases[i] = new Vector2 { X = x, Y = y };

            var gem = world.CreateGameObject($"PlatGem_{i}");
            gem.SetTag("Gem");
            var tr = gem.GetOrAddTransform();
            tr.Translation = new Vector3 { X = x, Y = y, Z = 0.05f + 0.0003f * i };
            tr.SetScale(new Vector3
            {
                X = Platformer2DConstants.GemDrawScale,
                Y = Platformer2DConstants.GemDrawScale,
                Z = 1f,
            });
            _ = gem.AddSprite(
                Platformer2DTextureKeys.Gem,
                new Vector4 { X = 1f, Y = 1f, Z = 1f, W = 1f },
                FullUv,
                sortOrder: 620 + i);

            var trigger = gem.GetOrAddTriggerVolume2D();
            if (trigger is not null)
            {
                trigger.Shape = 1;
                trigger.Radius = Platformer2DConstants.GemTriggerRadius;
            }

            var pickup = gem.GetOrAddPickup();
            pickup?.SetItemId("gem");
            if (pickup is not null)
            {
                pickup.AutoCollectOnTriggerEnter = 1;
                pickup.DestroyOwnerOnCollect = 1;
            }

            _gems[i] = gem;
            _gemAlive[i] = true;
        }
    }

    private GameObject SpawnGoalAndFlow(GameWorld world)
    {
        var flow = world.CreateGameObject("PlatGameFlow");
        _gameState = flow.GetOrAddGameState();
        _gameState?.PushState(AfireGameFlowState.AfireGameFlowState_Playing);

        var goal = world.CreateGameObject("PlatGoalTrigger");
        goal.GetOrAddTransform().Translation = new Vector3
        {
            X = Platformer2DConstants.GoalCenterX,
            Y = Platformer2DConstants.GoalCenterY,
            Z = 0f,
        };

        var trigger = goal.GetOrAddTriggerVolume2D();
        if (trigger is not null)
        {
            trigger.Shape = 0;
            trigger.HalfExtents = new Vector2
            {
                X = Platformer2DConstants.GoalHalfW,
                Y = Platformer2DConstants.GoalHalfH,
            };
        }

        var flowTrig = goal.GetOrAddGameFlowTrigger();
        if (flowTrig is not null)
        {
            flowTrig.Source = AfireGameFlowTriggerSource.AfireGameFlowTriggerSource_TriggerEnter;
            flowTrig.TargetState = AfireGameFlowState.AfireGameFlowState_Victory;
            flowTrig.SetInstigatorNameFilter("Player");
            flowTrig.SetStateOwner(flow);
        }

        _goalGlow = world.CreateGameObject("PlatGoalGlow");
        _goalGlowTr = _goalGlow.GetOrAddTransform();
        _goalGlowTr.Translation = new Vector3
        {
            X = Platformer2DConstants.GoalCenterX,
            Y = Platformer2DConstants.GoalCenterY + 0.35f,
            Z = 0.02f,
        };
        _goalGlowTr.SetScale(new Vector3 { X = 1.6f, Y = 1.6f, Z = 1f });
        _ = _goalGlow.AddSprite(
            Platformer2DConstants.HudWhite,
            new Vector4 { X = 1f, Y = 0.88f, Z = 0.35f, W = 0.18f },
            FullUv,
            sortOrder: 15);
        var glowBlend = _goalGlow.GetOrAddBlendMode();
        if (glowBlend is not null)
        {
            glowBlend.Mode = Platformer2DConstants.BlendModeAdditive;
        }

        _goalGlow.SetActive(false);

        var flag = world.CreateGameObject("PlatGoalFlag");
        _goalFlagTr = flag.GetOrAddTransform();
        _goalFlagTr.Translation = new Vector3
        {
            X = Platformer2DConstants.GoalCenterX,
            Y = Platformer2DConstants.GoalCenterY + 0.95f,
            Z = 0.03f,
        };
        _goalFlagTr.SetScale(new Vector3 { X = 1.35f, Y = 2.1f, Z = 1f });
        _ = flag.AddSprite(
            Platformer2DConstants.GoalFlagTexture,
            new Vector4 { X = 1f, Y = 1f, Z = 1f, W = 1f },
            FullUv,
            sortOrder: 18);

        return flow;
    }

    private GameObject SpawnCamera(GameWorld world)
    {
        var bounds = world.CreateGameObject("PlatCameraBounds");
        bounds.GetOrAddTransform().Translation = new Vector3
        {
            X = Platformer2DConstants.CameraBoundsCenterX,
            Y = Platformer2DConstants.CameraBoundsCenterY,
            Z = 0f,
        };
        var boundsComp = bounds.GetOrAddCameraBounds2D();
        if (boundsComp is not null)
        {
            boundsComp.HalfExtents = new Vector2
            {
                X = Platformer2DConstants.CameraBoundsHalfW,
                Y = Platformer2DConstants.CameraBoundsHalfH,
            };
        }

        var camGo = world.CreateGameObject("MainCamera");
        var camTr = camGo.GetOrAddTransform();
        camTr.Translation = new Vector3
        {
            X = Platformer2DConstants.PlayerSpawnX,
            Y = Platformer2DConstants.PlayerSpawnY + 1.2f,
            Z = 0f,
        };

        var cam = camGo.GetOrAddCamera2D();
        if (cam is not null)
        {
            cam.HalfExtentY = Platformer2DConstants.CameraHalfExtentY;
            cam.SetPriority(100);
        }

        var rig = camGo.GetOrAddCamera2DRig();
        if (rig is not null && _player is not null)
        {
            rig.Mode = Platformer2DConstants.CameraRigModeBoundedFollow;
            rig.SetTarget(_player);
            rig.TargetOffset = new Vector3 { X = 0f, Y = Platformer2DConstants.CameraTargetOffsetY, Z = 0f };
            rig.FollowSmoothRate = Platformer2DConstants.CameraFollowSmooth;
            rig.UseBounds = 1;
        }

        _cameraShake = camGo.GetOrAddScreenShake();
        return camGo;
    }

    private void RespawnPlayerAtSpawn(float z)
    {
        _spawnPos = new Vector3
        {
            X = Platformer2DConstants.PlayerSpawnX,
            Y = Platformer2DConstants.PlayerSpawnY,
            Z = z,
        };
        if (_playerTr is not null)
        {
            _playerTr.Translation = _spawnPos;
        }

        _playerRb?.SetVelocityX(0f);
        _playerRb?.SetVelocityY(0f);
    }

    private void RefreshGems(GameWorld world)
    {
        var alive = 0;
        for (var i = 0; i < _gems.Length; i++)
        {
            var gem = _gems[i];
            var present = gem is not null && world.IsGameObjectAlive(gem);
            var collected = false;
            if (present)
            {
                var pickup = gem!.GetPickup();
                collected = pickup is not null && pickup.IsCollected() != 0;
            }

            var aliveNow = present && !collected;
            if (_gemAlive[i] && !aliveNow)
            {
                var basePos = _gemBases[i];
                _explosions.SpawnGemPickup(basePos.X, basePos.Y);
                if (_player is not null)
                {
                    PlayPresetSound(_player, ProceduralSoundPreset.Collectible, 0.88f);
                }
            }

            _gemAlive[i] = aliveNow;
            if (!aliveNow || gem is null)
            {
                continue;
            }

            alive++;
            var tr = gem.GetOrAddTransform();
            var bob = MathF.Sin(_sceneTime * 4.2f + i * 0.73f) * 0.08f;
            var spin = MathF.Sin(_sceneTime * 2.6f + i * 0.41f) * 0.04f;
            var pulse = Platformer2DConstants.GemDrawScale
                        * (0.96f + 0.08f * MathF.Sin(_sceneTime * 5.5f + i));
            tr.Translation = new Vector3
            {
                X = _gemBases[i].X,
                Y = _gemBases[i].Y + bob,
                Z = 0.05f + 0.0003f * i,
            };
            var rotation = PlatformerInterop.QuaternionZ(spin);
            tr.SetRotation(rotation);
            tr.SetScale(new Vector3 { X = pulse, Y = pulse, Z = 1f });
        }

        _gemsCollected = Platformer2DConstants.GemCount - alive;
    }

    private void UpdateGoalPresentation(float deltaSeconds, bool goalReached)
    {
        _goalPulse += deltaSeconds;
        var pulse = 0.92f + 0.08f * MathF.Sin(_goalPulse * (goalReached ? 5.5f : 2.8f));
        if (_goalGlowTr is not null)
        {
            var glowScale = goalReached ? 2.2f : 1.6f;
            _goalGlowTr.SetScale(new Vector3 { X = glowScale * pulse, Y = glowScale * pulse, Z = 1f });
        }

        if (_goalFlagTr is not null)
        {
            var sway = MathF.Sin(_goalPulse * 3.4f) * 0.06f;
            var rotation = PlatformerInterop.QuaternionZ(sway);
            _goalFlagTr.SetRotation(rotation);
            _goalFlagTr.SetScale(new Vector3 { X = 1.35f * pulse, Y = 2.1f * pulse, Z = 1f });
        }
    }

    private static Vector3 Normalize(Vector3 v)
    {
        var len = MathF.Sqrt(v.X * v.X + v.Y * v.Y + v.Z * v.Z);
        if (len < 1e-6f)
        {
            return v;
        }

        return new Vector3 { X = v.X / len, Y = v.Y / len, Z = v.Z / len };
    }
}

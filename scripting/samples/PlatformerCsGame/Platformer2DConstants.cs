#nullable enable

#pragma warning disable CS0618 // CollisionFilter2D.LayerBit is the script mirror of the C++ helper.

using Afire.Bindings;

namespace PlatformerCsGame;

/// <summary>Mirrors C++ <c>Platformer2D::Config</c> + <c>Platformer2DDemo</c> level tables.</summary>
internal static class Platformer2DConstants
{
    public const float PlayerMaxHealth = 100f;
    public const float EnemyBulletDamage = 5f;
    public const float FallDamage = 5f;
    public const float PlayerHurtCooldownSeconds = 0.55f;

    public const float PlayerHalfW = 0.40f;
    public const float PlayerHalfH = 0.54f;
    public const float PlayerSpawnX = -8.5f;
    public const float GroundSurfaceY = 0f;
    public const float PlayerMoveSpeed = 11.0f;
    public const float PlayerJumpSpeed = 13.2f;
    public const float MoveSpeedThreshold = 0.8f;
    public const float FallRespawnY = -8.0f;

    public const float EnemyHalfW = 0.36f;
    public const float EnemyHalfH = 0.42f;
    public const float EnemyDrawScale = 0.88f;
    public const float EnemyPatrolSpeed = 2.2f;
    public const float EnemyBobAmplitude = 0.05f;
    public const float EnemyShootRangeX = 14.0f;
    public const float EnemyShootRangeY = 7.5f;
    public const float EnemyHurtboxRadius = 0.68f;

    public const int MaxEnemyBullets = 12;
    public const int MaxPlayerBullets = 10;

    public const float PlayerBulletSpeed = 13.5f;
    public const float EnemyBulletSpeed = 7.0f;
    public const float BulletLifetimeSeconds = 3.6f;
    public const float PlayerBulletDrawScale = 0.40f;
    public const float EnemyBulletDrawScale = 0.42f;
    public const float PlayerBulletHalfW = 0.050f;
    public const float PlayerBulletHalfH = 0.032f;
    public const float EnemyBulletHalfW = 0.055f;
    public const float EnemyBulletHalfH = 0.035f;

    public const float BulletCullMinX = -18f;
    public const float BulletCullMaxX = 54f;
    public const float BulletCullMinY = -14f;
    public const float BulletCullMaxY = 12f;

    public const int ExplosionMaxParticles = 72;
    public const int ExplosionBurstCount = 10;

    public const float LavaDamagePerSecond = 22f;
    public const float MeleeHitRadius = 1.05f;
    public const float MeleeArcHalfAngleRadians = 0.85f;

    public const float GemDrawScale = 0.72f;
    public const float GemTriggerRadius = 0.55f;

    public const float GoalCenterX = 43.2f;
    public const float GoalCenterY = 7.55f;
    public const float GoalHalfW = 4.8f;
    public const float GoalHalfH = 1.1f;

    public const float CameraHalfExtentY = 8.5f;
    public const float CameraBoundsCenterX = 21.0f;
    public const float CameraBoundsCenterY = 3.75f;
    public const float CameraBoundsHalfW = 29.0f;
    public const float CameraBoundsHalfH = 5.25f;
    public const float CameraFollowSmooth = 7.5f;
    public const float CameraTargetOffsetY = 1.48f;
    public const int CameraRigModeBoundedFollow = 2;

    public const float PhysicsGravityY = -32f;
    public const float PhysicsMaxFallSpeed = 46f;
    public const float BackgroundAnchorX = 20f;
    public const uint PlayerAtlasRows = 1;

    /// <summary>GLFW key J. <c>InputKeyCodes</c> has no J entry.</summary>
    public const int KeyAttack = 74;

    public const int BlendModeAlphaOver = 1;
    public const int BlendModeAdditive = 5;
    public const int HurtboxShapeCircle = 0;
    public const int HurtboxShapeBox = 1;
    public const int HitboxShapeArc = 1;
    public const int ProjectileShapeBox = 1;
    public const int DamageZoneShapeBox = 1;
    public const int SpriteLightDirectionalLambert = 1;

    /// <summary>Layer index for <see cref="CollisionFilter2D.LayerBit"/> (C++ <c>LayerBit(1)</c>).</summary>
    public const uint GemHurtbox = 1;
    public const uint WeaponQuery = 2;
    public const uint EnemyHurtbox = 3;
    public const uint PlayerHurtbox = 4;
    public const uint EnemyBulletQuery = 5;
    public const uint HazardQuery = 6;

    public static ushort GemHurtboxBits => CollisionFilter2D.LayerBit(GemHurtbox);
    public static ushort WeaponQueryBits => CollisionFilter2D.LayerBit(WeaponQuery);
    public static ushort EnemyHurtboxBits => CollisionFilter2D.LayerBit(EnemyHurtbox);
    public static ushort PlayerHurtboxBits => CollisionFilter2D.LayerBit(PlayerHurtbox);
    public static ushort EnemyBulletQueryBits => CollisionFilter2D.LayerBit(EnemyBulletQuery);
    public static ushort HazardQueryBits => CollisionFilter2D.LayerBit(HazardQuery);
    public static ushort AllLayersMask => CollisionFilter2D.AllLayersMask();

    public const string EnemyAtlas = "afire/plat/enemy_atlas";
    public const string PlayerBulletTexture = "afire/plat/player_bullet";
    public const string EnemyBulletTexture = "afire/plat/enemy_bullet";
    public const string BackgroundSky = "afire/plat/bg_sky";
    public const string BackgroundMountains = "afire/plat/bg_mountains";
    public const string BackgroundHills = "afire/plat/bg_hills";
    public const string BackgroundCloud = "afire/plat/bg_cloud";
    public const string GoalFlagTexture = "afire/plat/goal_flag";
    public const string HudWhite = "afire/plat/hud_white";

    public static readonly float PlayerSpawnY = GroundSurfaceY + PlayerHalfH;

    /// <summary>Platform AABB corners (x0,y0,x1,y1) — same as C++ <c>Platformer2DDemo::kPlatforms</c>.</summary>
    public static readonly float[,] Platforms =
    {
        { -12.0f, -3.25f, 54.0f, 0.0f },
        { -7.25f, 0.2f, -0.2f, 0.95f },
        { 0.05f, 0.9f, 4.35f, 1.52f },
        { 5.65f, 1.95f, 9.15f, 2.42f },
        { 10.35f, 2.85f, 14.85f, 3.38f },
        { 16.1f, 3.82f, 20.9f, 4.32f },
        { 22.35f, 4.68f, 27.85f, 5.22f },
        { 30.2f, 5.82f, 36.25f, 6.38f },
        { 38.8f, 6.92f, 48.5f, 7.55f },
        { 17.85f, 0.52f, 24.15f, 1.08f },
        { 26.4f, 0.82f, 32.1f, 1.38f },
        { 7.85f, 0.18f, 11.15f, 0.62f },
        { -11.0f, 0.0f, -9.2f, 1.75f },
        { 33.85f, 3.15f, 38.65f, 3.68f },
        { 41.5f, 3.95f, 48.25f, 4.48f },
        { 13.85f, 5.05f, 17.65f, 5.55f },
    };

    public static readonly uint[] PlatformTileNumbers =
    {
        1, 1, 2, 3, 20, 40, 2, 3, 1, 4, 20, 40, 3, 20, 1, 2,
    };

    /// <summary>Indices with one-way platforms (C++ i==5 || i==11).</summary>
    public static readonly int[] OneWayPlatformIndices = { 5, 11 };

    public static readonly float[,] GemSpawns =
    {
        { -5.2f, 1.25f },
        { 2.35f, 1.95f },
        { 7.4f, 2.85f },
        { 12.6f, 3.75f },
        { 18.5f, 4.75f },
        { 25.1f, 5.65f },
        { 33.2f, 6.85f },
        { 43.3f, 8.05f },
        { 21.0f, 1.55f },
        { 29.25f, 1.65f },
        { 9.5f, 0.95f },
        { 36.2f, 4.25f },
        { -6.5f, 2.15f },
        { 35.25f, 4.05f },
        { 15.75f, 6.05f },
        { 45.0f, 5.35f },
    };

    /// <summary>World XY plus patrol span (x, y, patrolMinX, patrolMaxX). C++ <c>Config::kEnemySpawns</c>.</summary>
    public static readonly float[,] EnemySpawns =
    {
        { -4.5f, 1.35f, -6.8f, -1.5f },
        { 7.4f, 2.82f, 6.2f, 8.8f },
        { 21.0f, 1.48f, 18.5f, 23.5f },
        { 32.8f, 3.55f, 30.8f, 34.8f },
    };

    public static int PlatformCount => Platforms.GetLength(0);
    public static int GemCount => GemSpawns.GetLength(0);
    public static int EnemyCount => EnemySpawns.GetLength(0);
}

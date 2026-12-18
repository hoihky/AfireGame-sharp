#nullable enable

using System.Runtime.InteropServices;
using Spark.Bindings;
using Spark.Bindings.Components;

namespace PlatformerCsGame;

/// <summary>
/// Script-side helpers for platformer combat APIs that are not wrapped on the generated component types.
/// The four <c>spark_projectile2_d_*</c> / hit-filter entry points live in <see cref="PlatformerNative"/>
/// because <c>Spark.Bindings.Native</c> is compiled in another assembly and cannot be extended with <c>partial</c>.
/// </summary>
internal static class PlatformerInterop
{
    public readonly struct PlatformerTextureInfo
    {
        public bool UsingKenneyTilesheet { get; init; }
        public uint PlayerAtlasColumns { get; init; }
        public uint EnemyAtlasColumns { get; init; }
    }

    /// <summary>
    /// Registers the demo textures once and reads <c>enemyAtlasColumns</c>.
    /// The generated <c>SparkPlatformer2DAssetsInfo</c> stops before that field.
    /// </summary>
    public static unsafe PlatformerTextureInfo RegisterDemoTextures(GameWorld world)
    {
        var info = default(PlatformerAssetsInfoNative);
        var ok = Native.spark_world_register_platformer2d_demo_textures(
            (SparkGameWorld*)world.Handle,
            (SparkPlatformer2DAssetsInfo*)&info);
        _ = info.UsingKenneyPlayerAtlas;
        _ = info.UsingKenneyGem;
        var playerColumns = info.PlayerAtlasColumns == 0 ? 5u : info.PlayerAtlasColumns;
        var enemyColumns = info.EnemyAtlasColumns == 0 || info.EnemyAtlasColumns > 64
            ? 1u
            : info.EnemyAtlasColumns;
        if (ok == 0)
        {
            playerColumns = 5;
            enemyColumns = 1;
        }

        return new PlatformerTextureInfo
        {
            UsingKenneyTilesheet = ok != 0 && info.UsingKenneyTilesheet != 0,
            PlayerAtlasColumns = playerColumns,
            EnemyAtlasColumns = enemyColumns,
        };
    }

    public static unsafe void Activate(
        this Projectile2DComponent projectile,
        Vector2 position,
        Vector2 velocity,
        GameObject? instigator)
    {
        var pos = position.ToNative();
        var vel = velocity.ToNative();
        PlatformerNative.spark_projectile2_d_activate(
            (SparkGameComponent*)projectile.Handle,
            &pos,
            &vel,
            instigator is null ? null : (SparkGameObject*)instigator.Handle);
    }

    public static void SetTargetFilter(this Projectile2DComponent projectile, in PhysicsQueryFilter2D filter)
    {
        unsafe
        {
            var native = ToNativeFilter(filter);
            PlatformerNative.spark_projectile2_d_set_target_filter(
                (SparkGameComponent*)projectile.Handle,
                &native);
        }
    }

    public static void SetTargetFilter(this AnimationHitbox2DComponent hitbox, in PhysicsQueryFilter2D filter)
    {
        unsafe
        {
            var native = ToNativeFilter(filter);
            PlatformerNative.spark_animation_hitbox2_d_set_query_filter(
                (SparkGameComponent*)hitbox.Handle,
                &native);
        }
    }

    public static void SetTargetFilter(this DamageZone2DComponent zone, in PhysicsQueryFilter2D filter)
    {
        unsafe
        {
            var native = ToNativeFilter(filter);
            PlatformerNative.spark_damage_zone2_d_set_target_filter(
                (SparkGameComponent*)zone.Handle,
                &native);
        }
    }

    public static unsafe void AddClipFrames(
        this SpriteAnimatorComponent animator,
        uint firstFrame,
        uint frameCount,
        float framesPerSecond,
        bool loop)
    {
        var clip = new SparkSpriteAnimationClip
        {
            firstFrame = firstFrame,
            frameCount = frameCount,
            framesPerSecond = framesPerSecond,
            loop = loop ? 1 : 0,
        };
        Native.spark_sprite_animator_add_clip((SparkGameComponent*)animator.Handle, &clip);
    }

    public static unsafe Vector4 ComputeUniformGridUv(uint columns, uint rows, uint frame)
    {
        SparkVector4 uv;
        Native.spark_sprite_animator_compute_uniform_grid_uv(
            columns == 0 ? 1u : columns,
            rows == 0 ? 1u : rows,
            frame,
            &uv);
        return Vector4.FromNative(uv);
    }

    public static Vector4 ComputeUniformGridUv(this GameWorld world, uint columns, uint rows, uint frame)
    {
        _ = world;
        return ComputeUniformGridUv(columns, rows, frame);
    }

    /// <summary>Z-axis rotation matching <c>Quaternion::FromAxisAngle(Vector3::UnitZ, radians)</c>.</summary>
    public static SparkQuaternion QuaternionZ(float radians)
    {
        var half = radians * 0.5f;
        return new SparkQuaternion
        {
            x = 0f,
            y = 0f,
            z = MathF.Sin(half),
            w = MathF.Cos(half),
        };
    }

    public static SparkQuaternion QuaternionIdentity => new() { w = 1f };

    public static unsafe float ApplyDamage(DamageableComponent damageable, float amount, GameObject? instigator)
    {
        return Native.spark_damageable_get_apply_damage(
            (SparkGameComponent*)damageable.Handle,
            amount,
            instigator is null ? null : (SparkGameObject*)instigator.Handle);
    }

    public static void NormalizeOrDefault(
        float dx,
        float dy,
        float defaultX,
        float defaultY,
        out float outX,
        out float outY)
    {
        var len2 = dx * dx + dy * dy;
        if (len2 < 1.0e-8f)
        {
            outX = defaultX;
            outY = defaultY;
            return;
        }

        var inv = 1f / MathF.Sqrt(len2);
        outX = dx * inv;
        outY = dy * inv;
    }

    private static SparkPhysicsQueryFilter2D ToNativeFilter(in PhysicsQueryFilter2D filter) => new()
    {
        queryCategoryBits = filter.QueryCategoryBits,
        queryMaskBits = filter.QueryMaskBits,
        hitSolids = filter.HitSolids ? 1 : 0,
        hitTriggers = filter.HitTriggers ? 1 : 0,
    };

    [StructLayout(LayoutKind.Sequential)]
    private struct PlatformerAssetsInfoNative
    {
        public int UsingKenneyTilesheet;
        public int UsingKenneyPlayerAtlas;
        public int UsingKenneyGem;
        public uint PlayerAtlasColumns;
        public uint EnemyAtlasColumns;
    }
}

/// <summary>
/// DllImport stubs for the four platformer combat entry points missing from <c>Native.g.cs</c>.
/// </summary>
internal static unsafe partial class PlatformerNative
{
    private const string Lib = "SparkInterop";

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void spark_projectile2_d_activate(
        SparkGameComponent* projectile,
        SparkVector2* worldPosition,
        SparkVector2* velocity,
        SparkGameObject* instigator);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void spark_projectile2_d_set_target_filter(
        SparkGameComponent* projectile,
        SparkPhysicsQueryFilter2D* filter);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void spark_animation_hitbox2_d_set_query_filter(
        SparkGameComponent* hitbox,
        SparkPhysicsQueryFilter2D* filter);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    public static extern void spark_damage_zone2_d_set_target_filter(
        SparkGameComponent* zone,
        SparkPhysicsQueryFilter2D* filter);
}

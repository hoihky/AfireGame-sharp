#nullable enable

using Spark.Bindings;
using Spark.Bindings.Components;

namespace PlatformerCsGame;

/// <summary>Strategy object for a pooled projectile. Player and enemy shots share <see cref="BulletPool"/>.</summary>
internal struct BulletProfile
{
    public float Speed;
    public float HalfW;
    public float HalfH;
    public float DrawScale;
    public float Lifetime;
    public float Damage;
    public Vector4 BaseTint;
    public int Shape;
    public PhysicsQueryFilter2D TargetFilter;
    public bool BlockOnSolidHit;

    public static BulletProfile Player() => new()
    {
        Speed = Platformer2DConstants.PlayerBulletSpeed,
        HalfW = Platformer2DConstants.PlayerBulletHalfW,
        HalfH = Platformer2DConstants.PlayerBulletHalfH,
        DrawScale = Platformer2DConstants.PlayerBulletDrawScale,
        Lifetime = Platformer2DConstants.BulletLifetimeSeconds,
        Damage = 1f,
        BaseTint = new Vector4 { X = 0.35f, Y = 0.88f, Z = 1f, W = 0.94f },
        Shape = Platformer2DConstants.ProjectileShapeBox,
        BlockOnSolidHit = true,
        TargetFilter = new PhysicsQueryFilter2D
        {
            QueryCategoryBits = Platformer2DConstants.WeaponQueryBits,
            QueryMaskBits = Platformer2DConstants.EnemyHurtboxBits,
            HitSolids = false,
            HitTriggers = true,
        },
    };

    public static BulletProfile Enemy() => new()
    {
        Speed = Platformer2DConstants.EnemyBulletSpeed,
        HalfW = Platformer2DConstants.EnemyBulletHalfW,
        HalfH = Platformer2DConstants.EnemyBulletHalfH,
        DrawScale = Platformer2DConstants.EnemyBulletDrawScale,
        Lifetime = Platformer2DConstants.BulletLifetimeSeconds,
        Damage = Platformer2DConstants.EnemyBulletDamage,
        BaseTint = new Vector4 { X = 1f, Y = 0.62f, Z = 0.28f, W = 0.90f },
        Shape = Platformer2DConstants.ProjectileShapeBox,
        BlockOnSolidHit = true,
        TargetFilter = new PhysicsQueryFilter2D
        {
            QueryCategoryBits = Platformer2DConstants.EnemyBulletQueryBits,
            QueryMaskBits = Platformer2DConstants.PlayerHurtboxBits,
            HitSolids = false,
            HitTriggers = true,
        },
    };
}

/// <summary>
/// Object pool of sprite projectiles. Motion and hits run in <c>Simulation.UpdateGameObjects</c>
/// (projectile <c>OnUpdate</c>). <see cref="Tick"/> only syncs age, tint, and cull.
/// </summary>
internal sealed class BulletPool
{
    private struct Slot
    {
        public bool Active;
        public GameObject? Object;
        public TransformComponent? Transform;
        public SpriteComponent? Sprite;
        public Projectile2DComponent? Projectile;
        public float Cx;
        public float Cy;
        public float Age;
        public BulletProfile Profile;
        /// <summary>Optional health observed before the hit step. The game polls <c>Health</c> itself.</summary>
        public float? HitHealthSnapshot;
    }

    private Slot[] _slots = Array.Empty<Slot>();

    public void Initialize(GameWorld world, string textureKey, int capacity, int sortOrderBase, string namePrefix)
    {
        Shutdown(world);
        if (capacity < 0)
        {
            capacity = 0;
        }

        _slots = new Slot[capacity];
        for (var i = 0; i < capacity; i++)
        {
            var go = world.CreateGameObject($"{namePrefix}_{i}");
            var tr = go.GetOrAddTransform();
            tr.Translation = new Vector3 { X = -120f, Y = -120f, Z = 0f };

            var blend = go.GetOrAddBlendMode();
            if (blend is not null)
            {
                blend.Mode = Platformer2DConstants.BlendModeAdditive;
            }

            var sprite = go.AddSprite(
                textureKey,
                new Vector4 { X = 1f, Y = 1f, Z = 1f, W = 0f },
                new Vector4 { X = 0f, Y = 0f, Z = 1f, W = 1f },
                sortOrderBase + i);
            var projectile = go.GetOrAddProjectile2D();
            _slots[i] = new Slot
            {
                Active = false,
                Object = go,
                Transform = tr,
                Sprite = sprite,
                Projectile = projectile,
            };
        }
    }

    public void Shutdown(GameWorld? world)
    {
        if (world is not null)
        {
            foreach (var slot in _slots)
            {
                if (slot.Object is not null && world.IsGameObjectAlive(slot.Object))
                {
                    world.DestroyGameObject(slot.Object);
                }
            }
        }

        _slots = Array.Empty<Slot>();
    }

    public bool TrySpawn(
        float originX,
        float originY,
        float dirX,
        float dirY,
        GameObject? instigator,
        in BulletProfile profile)
    {
        PlatformerInterop.NormalizeOrDefault(dirX, dirY, 1f, 0f, out dirX, out dirY);
        for (var i = 0; i < _slots.Length; i++)
        {
            if (_slots[i].Active || _slots[i].Projectile is null)
            {
                continue;
            }

            var projectile = _slots[i].Projectile!;
            _slots[i].Profile = profile;
            ApplyProfile(projectile, profile);
            if (instigator is not null)
            {
                projectile.SetInstigator(instigator);
            }

            var spawnX = originX + dirX * 0.35f;
            var spawnY = originY + dirY * 0.12f;
            var velocity = new Vector2 { X = dirX * profile.Speed, Y = dirY * profile.Speed };
            projectile.Activate(new Vector2 { X = spawnX, Y = spawnY }, velocity, instigator);
            if (projectile.IsActive() == 0)
            {
                continue;
            }

            _slots[i].Active = true;
            _slots[i].Cx = spawnX;
            _slots[i].Cy = spawnY;
            _slots[i].Age = 0f;
            _slots[i].HitHealthSnapshot = null;
            var tr = _slots[i].Transform;
            if (tr is not null)
            {
                tr.Translation = new Vector3 { X = spawnX, Y = spawnY, Z = 0.06f };
                tr.SetUniformScale(profile.DrawScale);
                var rotation = PlatformerInterop.QuaternionZ(MathF.Atan2(dirY * profile.Speed, dirX * profile.Speed));
                tr.SetRotation(rotation);
            }

            _slots[i].Sprite?.SetTint(profile.BaseTint);
            return true;
        }

        return false;
    }

    /// <summary>Records player (or other) health on active slots before the projectile hit step.</summary>
    public void NoteHitHealthSnapshot(float? health)
    {
        for (var i = 0; i < _slots.Length; i++)
        {
            if (_slots[i].Active)
            {
                _slots[i].HitHealthSnapshot = health;
            }
        }
    }

    /// <summary>True when a noted snapshot is higher than <paramref name="current"/> after the hit step.</summary>
    public bool ObservedHealthDrop(float current)
    {
        for (var i = 0; i < _slots.Length; i++)
        {
            if (_slots[i].HitHealthSnapshot is float before && current < before)
            {
                return true;
            }
        }

        return false;
    }

    /// <summary>
    /// Tint, lifetime fade, and world cull. Does not call projectile <c>OnUpdate</c>
    /// — that already ran in <c>Simulation.UpdateGameObjects</c>.
    /// </summary>
    public void Tick(float deltaSeconds, float cullMinX, float cullMaxX, float cullMinY, float cullMaxY)
    {
        for (var i = 0; i < _slots.Length; i++)
        {
            if (!_slots[i].Active || _slots[i].Projectile is null || _slots[i].Object is null)
            {
                continue;
            }

            if (_slots[i].Projectile!.IsActive() == 0)
            {
                DeactivateSlot(ref _slots[i]);
                continue;
            }

            _slots[i].Age += deltaSeconds;
            var tr = _slots[i].Transform;
            if (tr is not null)
            {
                var pos = tr.Translation;
                _slots[i].Cx = pos.X;
                _slots[i].Cy = pos.Y;
            }

            var sprite = _slots[i].Sprite;
            if (sprite is not null)
            {
                var age = _slots[i].Age;
                var life = _slots[i].Profile.Lifetime;
                var pulse = 0.78f + 0.22f * MathF.Sin(age * 18f);
                var fadeDen = life * 0.28f;
                var fade = 1f;
                if (fadeDen > 1.0e-4f)
                {
                    fade = 1f - Math.Clamp((age - life * 0.72f) / fadeDen, 0f, 1f);
                }

                var tint = _slots[i].Profile.BaseTint;
                sprite.SetTint(new Vector4
                {
                    X = tint.X,
                    Y = tint.Y + 0.08f * pulse,
                    Z = tint.Z,
                    W = tint.W * (0.55f + 0.35f * pulse) * fade,
                });
            }

            var cx = _slots[i].Cx;
            var cy = _slots[i].Cy;
            if (cx < cullMinX || cx > cullMaxX || cy < cullMinY || cy > cullMaxY)
            {
                DeactivateSlot(ref _slots[i]);
            }
        }
    }

    public void DeactivateAll()
    {
        for (var i = 0; i < _slots.Length; i++)
        {
            DeactivateSlot(ref _slots[i]);
        }
    }

    private static void ApplyProfile(Projectile2DComponent projectile, in BulletProfile profile)
    {
        projectile.Shape = profile.Shape;
        if (profile.Shape == Platformer2DConstants.ProjectileShapeBox)
        {
            projectile.SetHalfExtents(new Vector2 { X = profile.HalfW, Y = profile.HalfH });
        }
        else
        {
            projectile.SetRadius(MathF.Max(profile.HalfW, profile.HalfH));
        }

        projectile.Damage = profile.Damage;
        projectile.SetTargetFilter(profile.TargetFilter);
        projectile.BlockOnSolidHit = profile.BlockOnSolidHit ? 1 : 0;
        projectile.LifetimeSeconds = profile.Lifetime;
        projectile.DestroyOwnerOnDeactivate = 0;
        projectile.DeactivateOnFirstHit = 1;
    }

    private static void DeactivateSlot(ref Slot slot)
    {
        slot.Projectile?.Deactivate();
        slot.Active = false;
        slot.Cx = 0f;
        slot.Cy = 0f;
        slot.Age = 0f;
        slot.HitHealthSnapshot = null;
        if (slot.Transform is not null)
        {
            slot.Transform.Translation = new Vector3 { X = -120f, Y = -120f, Z = 0f };
            var identity = PlatformerInterop.QuaternionIdentity;
            slot.Transform.SetRotation(identity);
        }

        if (slot.Sprite is not null)
        {
            var tint = slot.Profile.BaseTint;
            slot.Sprite.SetTint(new Vector4 { X = tint.X, Y = tint.Y, Z = tint.Z, W = 0f });
        }
    }
}

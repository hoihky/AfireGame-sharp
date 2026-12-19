#nullable enable

using Afire.Bindings;
using Afire.Bindings.Components;

namespace PlatformerCsGame;

/// <summary>Patrolling shooters from <c>Config::kEnemySpawns</c>. Defeat is polled from <c>Health</c>.</summary>
internal sealed class EnemySquad
{
    private sealed class Enemy
    {
        public bool Alive;
        public GameObject? Object;
        public TransformComponent? Transform;
        public SpriteComponent? Sprite;
        public HealthComponent? Health;
        public float PatrolMinX;
        public float PatrolMaxX;
        public float PatrolDir = 1f;
        public float FireCooldown;
        public float AttackFlashTimer;
        public float BobPhase;
        public float BaseY;
    }

    private readonly List<GameObject> _pendingDestroys = new();
    private Enemy[] _enemies = Array.Empty<Enemy>();
    private Vector4 _idleUv;
    private Vector4 _attackUv;

    public int DefeatedCount { get; private set; }
    public int TotalCount => _enemies.Length;

    public void Load(GameWorld world, Vector4 idleUv, Vector4 attackUv)
    {
        Clear(world);
        _idleUv = idleUv;
        _attackUv = attackUv;
        DefeatedCount = 0;
        var count = Platformer2DConstants.EnemyCount;
        _enemies = new Enemy[count];
        for (var i = 0; i < count; i++)
        {
            var ex = Platformer2DConstants.EnemySpawns[i, 0];
            var ey = Platformer2DConstants.EnemySpawns[i, 1];
            var patrolMin = Platformer2DConstants.EnemySpawns[i, 2];
            var patrolMax = Platformer2DConstants.EnemySpawns[i, 3];
            _enemies[i] = CreateEnemy(world, i, ex, ey, patrolMin, patrolMax, 710 + i);
        }
    }

    public void Tick(
        float deltaSeconds,
        float sceneTime,
        float playerX,
        float playerY,
        BulletPool enemyBullets,
        in BulletProfile enemyBulletProfile)
    {
        for (var i = 0; i < _enemies.Length; i++)
        {
            var enemy = _enemies[i];
            if (!enemy.Alive || enemy.Transform is null)
            {
                continue;
            }

            var pos = enemy.Transform.Translation;
            pos = new Vector3
            {
                X = pos.X + enemy.PatrolDir * Platformer2DConstants.EnemyPatrolSpeed * deltaSeconds,
                Y = pos.Y,
                Z = pos.Z,
            };
            if (pos.X <= enemy.PatrolMinX)
            {
                pos = new Vector3 { X = enemy.PatrolMinX, Y = pos.Y, Z = pos.Z };
                enemy.PatrolDir = 1f;
            }
            else if (pos.X >= enemy.PatrolMaxX)
            {
                pos = new Vector3 { X = enemy.PatrolMaxX, Y = pos.Y, Z = pos.Z };
                enemy.PatrolDir = -1f;
            }

            var bob = MathF.Sin(sceneTime * 3.2f + enemy.BobPhase) * Platformer2DConstants.EnemyBobAmplitude;
            pos = new Vector3 { X = pos.X, Y = enemy.BaseY + bob, Z = pos.Z };
            enemy.Transform.Translation = pos;
            var sx = enemy.PatrolDir < 0f
                ? -Platformer2DConstants.EnemyDrawScale
                : Platformer2DConstants.EnemyDrawScale;
            enemy.Transform.SetScale(new Vector3
            {
                X = sx,
                Y = Platformer2DConstants.EnemyDrawScale,
                Z = 1f,
            });

            if (enemy.Sprite is not null)
            {
                if (enemy.AttackFlashTimer > 0f)
                {
                    enemy.AttackFlashTimer = MathF.Max(0f, enemy.AttackFlashTimer - deltaSeconds);
                    enemy.Sprite.SetUvRect(_attackUv);
                }
                else
                {
                    enemy.Sprite.SetUvRect(_idleUv);
                }
            }

            enemy.FireCooldown -= deltaSeconds;
            if (enemy.FireCooldown > 0f)
            {
                continue;
            }

            var dx = playerX - pos.X;
            var dy = playerY - pos.Y;
            if (MathF.Abs(dx) > Platformer2DConstants.EnemyShootRangeX
                || MathF.Abs(dy) > Platformer2DConstants.EnemyShootRangeY)
            {
                continue;
            }

            var playerAhead = (enemy.PatrolDir > 0f && dx > 0.75f) || (enemy.PatrolDir < 0f && dx < -0.75f);
            if (!playerAhead)
            {
                continue;
            }

            if (TrySpawnEnemyBullet(enemy, playerX, playerY, enemyBullets, enemyBulletProfile))
            {
                enemy.FireCooldown = 2.35f + 0.45f * (i % 3);
            }
            else
            {
                enemy.FireCooldown = 0.45f;
            }
        }
    }

    /// <summary>Enemies whose <c>Health</c> reached zero since the last projectile step.</summary>
    public void DefeatDead(GameWorld world, ExplosionFx explosions)
    {
        for (var i = 0; i < _enemies.Length; i++)
        {
            var enemy = _enemies[i];
            if (!enemy.Alive || enemy.Object is null)
            {
                continue;
            }

            if (!world.IsGameObjectAlive(enemy.Object))
            {
                enemy.Alive = false;
                enemy.Object = null;
                enemy.Transform = null;
                enemy.Sprite = null;
                enemy.Health = null;
                DefeatedCount++;
                continue;
            }

            var health = enemy.Health;
            var dead = health is null || health.Current <= 0f || health.IsAlive() == 0;
            if (!dead)
            {
                continue;
            }

            OnEnemyDied(enemy.Object, explosions);
        }
    }

    public void OnEnemyDied(GameObject enemy, ExplosionFx explosions)
    {
        for (var i = 0; i < _enemies.Length; i++)
        {
            var slot = _enemies[i];
            if (!slot.Alive || slot.Object is null || slot.Object.Handle != enemy.Handle)
            {
                continue;
            }

            var pos = slot.Transform?.Translation ?? default;
            explosions.SpawnMeleeDefeat(pos.X, pos.Y);
            slot.Alive = false;
            slot.Object = null;
            slot.Transform = null;
            slot.Sprite = null;
            slot.Health = null;
            DefeatedCount++;
            _pendingDestroys.Add(enemy);
            return;
        }
    }

    public void FlushPendingDestroys(GameWorld world)
    {
        foreach (var enemy in _pendingDestroys)
        {
            if (world.IsGameObjectAlive(enemy))
            {
                world.DestroyGameObject(enemy);
            }
        }

        _pendingDestroys.Clear();
    }

    private Enemy CreateEnemy(
        GameWorld world,
        int index,
        float worldX,
        float worldY,
        float patrolMinX,
        float patrolMaxX,
        int sortOrder)
    {
        var ego = world.CreateGameObject("PlatEnemy");
        var tr = ego.GetOrAddTransform();
        tr.Translation = new Vector3 { X = worldX, Y = worldY, Z = 0.045f + 0.0002f * index };
        tr.SetScale(new Vector3
        {
            X = Platformer2DConstants.EnemyDrawScale,
            Y = Platformer2DConstants.EnemyDrawScale,
            Z = 1f,
        });
        var sprite = ego.AddSprite(
            Platformer2DConstants.EnemyAtlas,
            new Vector4 { X = 1f, Y = 1f, Z = 1f, W = 1f },
            _idleUv,
            sortOrder);

        var hurt = ego.GetOrAddHurtbox2D();
        if (hurt is not null)
        {
            hurt.Shape = Platformer2DConstants.HurtboxShapeCircle;
            hurt.Radius = Platformer2DConstants.EnemyHurtboxRadius;
            hurt.SetCategoryBits(Platformer2DConstants.EnemyHurtboxBits);
            hurt.SetMaskBits(Platformer2DConstants.AllLayersMask);
        }

        _ = ego.AddRigidbody2D(AfireRigidbodyBodyType2D.AfireRigidbodyBodyType2D_Static, 0f);
        var health = ego.GetOrAddHealth();
        if (health is not null)
        {
            health.Maximum = 1f;
            health.Current = 1f;
        }

        return new Enemy
        {
            Alive = true,
            Object = ego,
            Transform = tr,
            Sprite = sprite,
            Health = health,
            PatrolMinX = patrolMinX,
            PatrolMaxX = patrolMaxX,
            PatrolDir = 1f,
            FireCooldown = 0.85f + 0.4f * index,
            AttackFlashTimer = 0f,
            BobPhase = 1.7f * index,
            BaseY = worldY,
        };
    }

    private static bool TrySpawnEnemyBullet(
        Enemy enemy,
        float playerX,
        float playerY,
        BulletPool enemyBullets,
        in BulletProfile profile)
    {
        if (!enemy.Alive || enemy.Transform is null)
        {
            return false;
        }

        var epos = enemy.Transform.Translation;
        PlatformerInterop.NormalizeOrDefault(
            playerX - epos.X,
            playerY - epos.Y,
            enemy.PatrolDir,
            0f,
            out var dirX,
            out var dirY);
        var spawned = enemyBullets.TrySpawn(
            epos.X + dirX * (Platformer2DConstants.EnemyHalfW * 0.95f),
            epos.Y + dirY * (Platformer2DConstants.EnemyHalfW * 0.35f) + Platformer2DConstants.EnemyHalfH * 0.08f,
            dirX,
            dirY,
            enemy.Object,
            profile);
        if (spawned)
        {
            enemy.AttackFlashTimer = 0.24f;
        }

        return spawned;
    }

    private void Clear(GameWorld world)
    {
        FlushPendingDestroys(world);
        for (var i = 0; i < _enemies.Length; i++)
        {
            var enemy = _enemies[i].Object;
            if (enemy is not null && world.IsGameObjectAlive(enemy))
            {
                world.DestroyGameObject(enemy);
            }
        }

        _enemies = Array.Empty<Enemy>();
        DefeatedCount = 0;
    }
}

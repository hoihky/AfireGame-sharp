#nullable enable

using Afire.Bindings;

namespace PlatformerCsGame;

/// <summary>
/// Thin facade over <c>VfxSubsystem</c>. Keys match C++ <c>Platformer2D::ExplosionFx</c>.
/// </summary>
internal sealed class ExplosionFx
{
    private const float SpawnZ = 0.08f;
    private GameWorld? _world;

    public void Initialize(GameWorld world) => _world = world;

    public void Shutdown() => _world = null;

    public void Tick(float deltaSeconds)
    {
        _ = deltaSeconds;
    }

    public void SpawnBurst(float worldX, float worldY, int particleCount = 0)
    {
        _ = particleCount;
        QueueAt("explosion", worldX, worldY, SpawnZ);
    }

    public void SpawnEnemyDefeat(float worldX, float worldY)
        => QueueAt("impact", worldX, worldY, SpawnZ + 0.01f);

    public void SpawnMeleeDefeat(float worldX, float worldY)
        => QueueAt("impact", worldX, worldY, SpawnZ + 0.01f);

    public void SpawnGemPickup(float worldX, float worldY)
    {
        QueueAt("coin_pop_2d", worldX, worldY, SpawnZ + 0.02f);
        QueueAt("loot_sparkle", worldX, worldY + 0.15f, SpawnZ + 0.03f);
    }

    public void SpawnLandDust(float worldX, float worldY)
    {
        QueueAt("footstep_puff_2d", worldX, worldY, SpawnZ - 0.01f);
        QueueAt("dust", worldX, worldY, SpawnZ - 0.015f);
    }

    public void SpawnJumpRing(float worldX, float worldY)
        => QueueAt("jump_ring_2d", worldX, worldY, SpawnZ - 0.02f);

    public void SpawnMuzzleFlash(float worldX, float worldY)
        => QueueAt("slash_arc_2d", worldX, worldY, SpawnZ + 0.02f);

    public void SpawnPlayerHurt(float worldX, float worldY)
    {
        QueueAt("block_impact_2d", worldX, worldY, SpawnZ + 0.01f);
        QueueAt("impact", worldX, worldY, SpawnZ + 0.012f);
    }

    public void SpawnGoalCelebration(float worldX, float worldY)
    {
        QueueAt("level_up", worldX, worldY + 0.6f, SpawnZ + 0.05f);
        QueueAt("confetti", worldX, worldY + 1.2f, SpawnZ + 0.06f);
        QueueAt("fireworks", worldX, worldY + 1.8f, SpawnZ + 0.07f);
    }

    private void QueueAt(string key, float worldX, float worldY, float z)
    {
        if (_world is null || key.Length == 0)
        {
            return;
        }

        _world.Simulation.PlayVfx(key, worldX, worldY, z);
    }
}

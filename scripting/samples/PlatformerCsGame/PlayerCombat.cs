#nullable enable

using Afire.Bindings;
using Afire.Bindings.Components;

namespace PlatformerCsGame;

/// <summary>Player weapon trigger and hurt iframe. Damage itself is applied by projectiles and damage zones.</summary>
internal sealed class PlayerCombat
{
    private float _hurtCooldown;

    public bool CanTakeHit => _hurtCooldown <= 0f;

    public void TickCooldown(float deltaSeconds, DamageableComponent? damageable)
    {
        if (_hurtCooldown > 0f)
        {
            _hurtCooldown = MathF.Max(0f, _hurtCooldown - deltaSeconds);
        }

        damageable?.SetInvulnerable(_hurtCooldown > 0f ? 1 : 0);
    }

    public bool TryFireOnAttackPressed(
        bool attackPressedThisFrame,
        float playerX,
        float playerY,
        bool facingLeft,
        GameObject? instigator,
        BulletPool playerBullets,
        in BulletProfile playerBulletProfile)
    {
        if (!attackPressedThisFrame)
        {
            return false;
        }

        var dirX = facingLeft ? -1f : 1f;
        return playerBullets.TrySpawn(
            playerX + dirX * (Platformer2DConstants.PlayerHalfW * 0.75f),
            playerY + Platformer2DConstants.PlayerHalfH * 0.08f,
            dirX,
            0f,
            instigator,
            playerBulletProfile);
    }

    /// <summary>Starts the hurt iframe after a polled health drop (bullets or lava).</summary>
    public void OnPlayerDamaged(Sprite2DCharacterAnimFsmComponent? animFsm)
    {
        _hurtCooldown = Platformer2DConstants.PlayerHurtCooldownSeconds;
        animFsm?.RequestHurt();
    }

    public void ClearIncoming(BulletPool enemyBullets)
    {
        enemyBullets.DeactivateAll();
        _hurtCooldown = 0f;
    }
}

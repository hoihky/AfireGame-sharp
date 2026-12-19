// Companion — standard lit scene submit (prefer <c>LitScene</c> / <c>LitSceneSubmitOptions</c>).
#nullable enable
namespace Afire.Bindings;

/// <summary>Instance-based standard lit submission (prefer over static helpers).</summary>
public sealed class StandardLitSceneSubmit
{
    private readonly GameWorld _world;

    public StandardLitSceneSubmit(GameWorld world) => _world = world;

    public void Submit(
        IEngineContext context,
        in Camera2D camera,
        in Vector3 lightDirectionWorld,
        in Vector3 lightColor,
        float lightIntensity,
        in Vector3 ambientColor,
        float sceneTimeSeconds,
        bool enableParticles = false,
        AfireSpriteSortMode spriteSortMode = AfireSpriteSortMode.AfireSpriteSortMode_SortOrderThenWorldY)
    {
        _world.Rendering.SubmitStandardLit(
            context,
            camera,
            lightDirectionWorld,
            lightColor,
            lightIntensity,
            ambientColor,
            sceneTimeSeconds,
            enableParticles,
            spriteSortMode);
    }
}

[Obsolete("Use world.Rendering.SubmitLit or new StandardLitSceneSubmit(world).Submit(...)")]
public static class SceneSubmit
{
    public static void StandardLit(
        GameWorld world,
        IEngineContext context,
        in Camera2D camera,
        in Vector3 lightDirectionWorld,
        in Vector3 lightColor,
        float lightIntensity,
        in Vector3 ambientColor,
        float sceneTimeSeconds,
        bool enableParticles = false,
        AfireSpriteSortMode spriteSortMode = AfireSpriteSortMode.AfireSpriteSortMode_SortOrderThenWorldY)
    {
        context.GetFramebufferSize(out int fbW, out int fbH);
        if (fbW <= 0)
        {
            fbW = 1;
        }
        if (fbH <= 0)
        {
            fbH = 1;
        }

        var viewProj = camera.ViewProjection(fbW, fbH);
        camera.BillboardBasisWorld(out var camRight, out var camUp);

        world.SubmitStandardLit(
            context,
            viewProj,
            camera.Position,
            lightDirectionWorld,
            lightColor,
            lightIntensity,
            ambientColor,
            enableParticles,
            camRight,
            camUp,
            sceneTimeSeconds,
            spriteSortMode);
    }
}

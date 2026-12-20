namespace Afire.Bindings.Agent;

/// <summary>
/// Additive helpers for consuming AI-generated assets from C# games.
/// Does not require AfireAgent, Studio, or an LLM — generated files are normal project assets.
/// </summary>
public static class GeneratedAssetPaths
{
    public const string DefaultRoot = "assets/generated";

    public static string MeshDirectory => $"{DefaultRoot}/meshes";
    public static string TextureDirectory => $"{DefaultRoot}/textures";
    public static string MaterialDirectory => $"{DefaultRoot}/materials";
    public static string VfxDirectory => $"{DefaultRoot}/vfx";
    public static string AudioDirectory => $"{DefaultRoot}/audio";
    public static string WorldDirectory => $"{DefaultRoot}/world";
    public static string SceneDirectory => $"{DefaultRoot}/scenes";
    public static string TilemapDirectory => $"{DefaultRoot}/tilemaps";
    public static string PrefabDirectory => $"{DefaultRoot}/prefabs";
    public static string SpriteDirectory => $"{DefaultRoot}/sprites";
    public static string AnimationDirectory => $"{DefaultRoot}/animation";
    public static string VolumeDirectory => $"{DefaultRoot}/volumes";

    /// <summary>Join a modality folder with a relative asset name under the generated root.</summary>
    public static string Under(string modalityFolder, string relativeName)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(modalityFolder);
        ArgumentException.ThrowIfNullOrWhiteSpace(relativeName);
        return $"{DefaultRoot}/{modalityFolder.Trim('/')}/{relativeName.TrimStart('/')}";
    }
}

/// <summary>
/// Modality ids mirror engine <c>Afire::AgentModality</c> for editor/tooling interop.
/// Game runtimes do not need this enum — load glTF/VFX/etc. by path as usual.
/// </summary>
public enum AgentAssetModality : byte
{
    Mesh = 0,
    Texture = 1,
    Material = 2,
    Vfx = 3,
    Audio = 4,
    WorldParams = 5,
    Scene = 6,
    Tilemap = 7,
    Prefab = 8,
    Sprite = 9,
    Animation = 10,
    EnvironmentVolume = 11,
}

#nullable enable

namespace Spark.Bindings.Components;

public sealed partial class TerrainComponent
{
    public void ApplyIslandFalloff(GameObject owner, float innerRadius, float outerRadius, float seabedY)
    {
        unsafe
        {
            Native.spark_terrain_apply_island_falloff(
                InteropPtr.Component(Handle),
                InteropPtr.Object(owner.Handle),
                innerRadius,
                outerRadius,
                seabedY);
        }
    }

    public bool TrySampleHeightWorld(GameObject owner, float worldX, float worldZ, out float heightY)
    {
        unsafe
        {
            float y = 0f;
            int ok = Native.spark_terrain_try_sample_height_world(
                InteropPtr.Component(Handle),
                InteropPtr.Object(owner.Handle),
                worldX,
                worldZ,
                &y);
            heightY = y;
            return ok != 0;
        }
    }
}

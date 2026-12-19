#nullable enable

namespace Spark.Bindings.Components;

public sealed partial class WaterBodyComponent
{
    public void RegenerateSurface(GameObject owner)
    {
        unsafe
        {
            Native.spark_water_body_regenerate_surface(
                InteropPtr.Component(Handle),
                InteropPtr.Object(owner.Handle));
        }
    }
}

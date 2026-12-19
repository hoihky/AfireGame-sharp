#nullable enable

namespace Afire.Bindings.Components;

public sealed partial class WaterBodyComponent
{
    public void RegenerateSurface(GameObject owner)
    {
        unsafe
        {
            Native.afire_water_body_regenerate_surface(
                InteropPtr.Component(Handle),
                InteropPtr.Object(owner.Handle));
        }
    }
}

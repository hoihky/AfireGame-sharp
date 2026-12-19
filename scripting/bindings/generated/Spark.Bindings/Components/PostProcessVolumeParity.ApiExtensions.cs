#nullable enable

namespace Spark.Bindings.Components;

public sealed partial class PostProcessVolumeComponent
{
    public void SetSsaoEnabled(bool enabled)
    {
        unsafe
        {
            Native.spark_post_process_volume_set_ssao_enabled(InteropPtr.Component(Handle), enabled ? 1 : 0);
        }
    }

    public void SetExposure(float exposure)
    {
        unsafe
        {
            Native.spark_post_process_volume_set_exposure(InteropPtr.Component(Handle), exposure);
        }
    }

    public void SetAmbientScale(float ambientScale)
    {
        unsafe
        {
            Native.spark_post_process_volume_set_ambient_scale(InteropPtr.Component(Handle), ambientScale);
        }
    }
}

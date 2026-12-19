#nullable enable
using System;
using System.Runtime.InteropServices;
using System.Text;

namespace Spark.Bindings;

/// <summary>Background music helpers on <see cref="IEngineContext"/> (SoundEngine).</summary>
public sealed partial class IEngineContext
{
    /// <summary>
    /// Loads a bundled/relative audio path and sets background music.
    /// Prefer paths like <c>assets/audio/time_for_adventure.mp3</c>.
    /// </summary>
    public bool TrySetBackgroundMusic(string assetPathUtf8, float volume = 0.28f, bool loop = true)
    {
        if (string.IsNullOrEmpty(assetPathUtf8))
        {
            return false;
        }

        unsafe
        {
            byte[] utf8 = Encoding.UTF8.GetBytes(assetPathUtf8 + "\0");
            fixed (byte* p = utf8)
            {
                return Native.spark_context_try_set_background_music(
                    InteropPtr.Context(Handle),
                    (sbyte*)p,
                    volume,
                    loop ? 1 : 0) != 0;
            }
        }
    }

    public void ClearBackgroundMusic()
    {
        unsafe
        {
            Native.spark_context_clear_background_music(InteropPtr.Context(Handle));
        }
    }
}

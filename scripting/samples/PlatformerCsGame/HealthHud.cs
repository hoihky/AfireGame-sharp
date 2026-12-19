#nullable enable

using Afire.Bindings;
using Afire.Bindings.Components;

namespace PlatformerCsGame;

/// <summary>
/// Top-left screen text for HP plus gem and enemy counts.
/// <c>MountPlatformerUiFont</c> is called by the game before <see cref="Initialize"/>.
/// </summary>
internal sealed class HealthHud
{
    private const float Margin = 14f;
    private TextOverlayComponent? _text;
    private string _lastLabel = "";

    public void Initialize(GameWorld world)
    {
        var textGo = world.CreateGameObject("PlatHealthText");
        _text = textGo.GetOrAddTextOverlay();
        if (_text is null)
        {
            return;
        }

        _text.FontSizePixels = 22f;
        _text.Color = new Vector3 { X = 0.96f, Y = 0.97f, Z = 1f };
        _text.Alpha = 1f;
        _text.SetVisible(1);
        _text.SetScreenPosition(Margin, Margin);
        _text.SetText("HP 100/100");
        _lastLabel = "HP 100/100";
    }

    public void Sync(
        IEngineContext context,
        float current,
        float maximum,
        int gems,
        int gemTotal,
        int enemiesDefeated,
        int enemyTotal,
        bool victory)
    {
        if (_text is null)
        {
            return;
        }

        context.GetFramebufferSize(out var width, out var height);
        var x = width > 0 ? Math.Clamp(Margin, 0f, Math.Max(0f, width - 8f)) : Margin;
        var y = height > 0 ? Math.Clamp(Margin, 0f, Math.Max(0f, height - 8f)) : Margin;
        _text.SetScreenPosition(x, y);
        if (height > 0)
        {
            _text.FontSizePixels = Math.Clamp(height * 0.028f, 16f, 26f);
        }

        var goal = victory ? "Goal reached!" : "Reach the flag";
        var label =
            $"HP {MathF.Round(current):0}/{MathF.Round(maximum):0}   Gems {gems}/{gemTotal}   {goal}   Enemies {enemiesDefeated}/{enemyTotal}";
        if (label == _lastLabel)
        {
            return;
        }

        _lastLabel = label;
        _text.SetText(label);
    }
}

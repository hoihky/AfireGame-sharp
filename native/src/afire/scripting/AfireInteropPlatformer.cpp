#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/config.hpp"
#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/Platformer2DDemo_detail.hpp"
#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/ui/text/Font.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Afire::Scripting;

namespace {

[[nodiscard]] bool TryMountUiFont(Afire::GameWorld& world) {
    if (world.GetUiFont()) {
        return true;
    }
    constexpr float kUiFontEmPx = 42.0F;
    auto uiFont = Afire::MakeShared<Afire::Font>();
    bool fontOk = uiFont->TryLoadTrueTypeFromFile(AFIRE_UI_FONT_PATH, kUiFontEmPx);
    if (!fontOk) {
        Afire::Utf8String buildTree(AFIRE_BUILD_ASSETS_DIR);
        buildTree.AppendUtf8("/fonts/Roboto-Regular.ttf");
        fontOk = uiFont->TryLoadTrueTypeFromFile(buildTree.CStr(), kUiFontEmPx);
    }
    if (!fontOk) {
        Afire::Utf8String srcTree(AFIRE_ASSETS_DIR);
        srcTree.AppendUtf8("/fonts/Roboto-Regular.ttf");
        fontOk = uiFont->TryLoadTrueTypeFromFile(srcTree.CStr(), kUiFontEmPx);
    }
    if (!fontOk) {
        fontOk = uiFont->TryLoadTrueTypeFromFile("assets/fonts/Roboto-Regular.ttf", kUiFontEmPx);
    }
    if (!fontOk) {
        return false;
    }
    world.SetUiFont(uiFont);
    auto uiBold = Afire::MakeShared<Afire::Font>();
    bool boldOk = uiBold->TryLoadTrueTypeFromFile(AFIRE_UI_BOLD_FONT_PATH, kUiFontEmPx);
    if (!boldOk) {
        Afire::Utf8String boldBuild(AFIRE_BUILD_ASSETS_DIR);
        boldBuild.AppendUtf8("/fonts/Roboto-Bold.ttf");
        boldOk = uiBold->TryLoadTrueTypeFromFile(boldBuild.CStr(), kUiFontEmPx);
    }
    if (!boldOk) {
        Afire::Utf8String boldSrc(AFIRE_ASSETS_DIR);
        boldSrc.AppendUtf8("/fonts/Roboto-Bold.ttf");
        boldOk = uiBold->TryLoadTrueTypeFromFile(boldSrc.CStr(), kUiFontEmPx);
    }
    if (boldOk) {
        world.SetUiBoldFont(uiBold);
    }
    return true;
}

void FillAssetsInfo(
        AfirePlatformer2DAssetsInfo* out,
        const bool kenneyTiles,
        const bool kenneyPlayer,
        const bool kenneyGem,
        const std::uint32_t playerCols,
        const std::uint32_t enemyCols) {
    if (out == nullptr) {
        return;
    }
    out->usingKenneyTilesheet = kenneyTiles ? 1 : 0;
    out->usingKenneyPlayerAtlas = kenneyPlayer ? 1 : 0;
    out->usingKenneyGem = kenneyGem ? 1 : 0;
    out->playerAtlasColumns = playerCols;
    out->enemyAtlasColumns = enemyCols;
}

Afire::SharedPtr<Afire::Texture2D> MakeHudWhitePixel() {
    Afire::Texture2D tex(Afire::Utf8String("PlatHudWhitePixel"));
    Afire::Array<std::uint8_t> px;
    px.Resize(4U);
    px[0] = 255;
    px[1] = 255;
    px[2] = 255;
    px[3] = 255;
    tex.SetPixels(1U, 1U, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeSkyGradient() {
    constexpr std::uint32_t kW = 4U;
    constexpr std::uint32_t kH = 128U;
    Afire::Texture2D tex(Afire::Utf8String("PlatBgSky"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(kH - 1U);
        const float powT = std::pow(t, 1.35F);
        const Afire::Vector3 top{0.10F, 0.16F, 0.42F};
        const Afire::Vector3 horizon{0.98F, 0.58F, 0.34F};
        const Afire::Vector3 rgb{
                top.x + (horizon.x - top.x) * powT,
                top.y + (horizon.y - top.y) * powT,
                top.z + (horizon.z - top.z) * powT};
        for (std::uint32_t x = 0; x < kW; ++x) {
            const std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 4U;
            px[i] = static_cast<std::uint8_t>(std::clamp(rgb.x * 255.0F, 0.0F, 255.0F));
            px[i + 1U] = static_cast<std::uint8_t>(std::clamp(rgb.y * 255.0F, 0.0F, 255.0F));
            px[i + 2U] = static_cast<std::uint8_t>(std::clamp(rgb.z * 255.0F, 0.0F, 255.0F));
            px[i + 3U] = 255;
        }
    }
    tex.SetPixels(kW, kH, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeHillSilhouette(const bool farLayer) {
    constexpr std::uint32_t kW = 256U;
    constexpr std::uint32_t kH = 64U;
    Afire::Texture2D tex(Afire::Utf8String(farLayer ? "PlatBgMountains" : "PlatBgHills"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    const Afire::Vector3 hillRgb =
            farLayer ? Afire::Vector3{0.18F, 0.22F, 0.34F} : Afire::Vector3{0.12F, 0.34F, 0.28F};
    for (std::uint32_t y = 0; y < kH; ++y) {
        for (std::uint32_t x = 0; x < kW; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(kW);
            const float waveA = std::sin(nx * 6.283F * (farLayer ? 1.4F : 2.2F)) * (farLayer ? 0.10F : 0.14F);
            const float waveB =
                    std::sin(nx * 6.283F * (farLayer ? 3.1F : 4.8F) + 1.2F) * (farLayer ? 0.05F : 0.08F);
            const float crest = (farLayer ? 0.42F : 0.28F) + waveA + waveB;
            const float ny = static_cast<float>(y) / static_cast<float>(kH);
            const bool inside = ny <= crest;
            const std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 4U;
            px[i] = static_cast<std::uint8_t>(hillRgb.x * 255.0F);
            px[i + 1U] = static_cast<std::uint8_t>(hillRgb.y * 255.0F);
            px[i + 2U] = static_cast<std::uint8_t>(hillRgb.z * 255.0F);
            px[i + 3U] = inside ? 255 : 0;
        }
    }
    tex.SetPixels(kW, kH, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeCloudBlob() {
    constexpr std::uint32_t kN = 48U;
    Afire::Texture2D tex(Afire::Utf8String("PlatBgCloud"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kN) * static_cast<std::size_t>(kN) * 4U);
    for (std::uint32_t y = 0; y < kN; ++y) {
        for (std::uint32_t x = 0; x < kN; ++x) {
            const float fx = (static_cast<float>(x) + 0.5F) / static_cast<float>(kN) - 0.5F;
            const float fy = (static_cast<float>(y) + 0.5F) / static_cast<float>(kN) - 0.5F;
            const float d = std::sqrt(fx * fx * 1.8F + fy * fy);
            const float alpha = std::clamp(1.0F - d * 2.2F, 0.0F, 1.0F);
            const std::size_t i = (static_cast<std::size_t>(y) * kN + x) * 4U;
            px[i] = 255;
            px[i + 1U] = 255;
            px[i + 2U] = 255;
            px[i + 3U] = static_cast<std::uint8_t>(alpha * alpha * 190.0F);
        }
    }
    tex.SetPixels(kN, kN, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeGoalFlag() {
    constexpr std::uint32_t kW = 24U;
    constexpr std::uint32_t kH = 40U;
    Afire::Texture2D tex(Afire::Utf8String("PlatGoalFlag"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        for (std::uint32_t x = 0; x < kW; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(kW);
            const float ny = static_cast<float>(y) / static_cast<float>(kH);
            bool inside = false;
            Afire::Vector3 rgb{0.0F, 0.0F, 0.0F};
            if (nx < 0.12F && ny > 0.05F) {
                inside = true;
                rgb = {0.42F, 0.30F, 0.18F};
            } else if (nx >= 0.12F && ny > 0.55F) {
                const int stripe = static_cast<int>((nx - 0.12F) * 14.0F) % 2;
                inside = true;
                rgb = stripe == 0 ? Afire::Vector3{0.95F, 0.18F, 0.22F} : Afire::Vector3{0.98F, 0.96F, 0.92F};
            } else if (nx >= 0.12F && ny > 0.38F) {
                inside = true;
                rgb = {0.95F, 0.82F, 0.18F};
            }
            const std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 4U;
            px[i] = static_cast<std::uint8_t>(rgb.x * 255.0F);
            px[i + 1U] = static_cast<std::uint8_t>(rgb.y * 255.0F);
            px[i + 2U] = static_cast<std::uint8_t>(rgb.z * 255.0F);
            px[i + 3U] = inside ? 255 : 0;
        }
    }
    tex.SetPixels(kW, kH, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

}  // namespace

extern "C" {

int afire_world_mount_platformer_ui_font(AfireGameWorld* world) {
    if (world == nullptr) {
        return 0;
    }
    return TryMountUiFont(*reinterpret_cast<Afire::GameWorld*>(world)) ? 1 : 0;
}

int afire_world_register_platformer2d_demo_textures(
        AfireGameWorld* world,
        AfirePlatformer2DAssetsInfo* outInfo) {
    if (world == nullptr) {
        return 0;
    }
    auto& w = *reinterpret_cast<Afire::GameWorld*>(world);

    auto platformTilesTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("PlatTilesheet"));
    const bool platformUsingKenney = TryLoadKenneySimplifiedPlatformerTilesheet(*platformTilesTex);
    if (!platformUsingKenney) {
        *platformTilesTex = Afire::Texture2D::CreateCheckerboard(
                256,
                32,
                Afire::Vector3{0.42F, 0.36F, 0.30F},
                Afire::Vector3{0.18F, 0.52F, 0.34F});
        platformTilesTex->GetName() = Afire::Utf8String("PlatCheckerFallback");
    }
    w.Assets().RegisterTexture(platformTilesTex, "afire/plat/kenney_simplified_tilesheet");

    auto playerAtlasTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("PlatPlayerAtlas"));
    std::uint32_t playerAtlasColumns = 5U;
    const bool playerUsingKenney = TryBuildKenneyPlayerAtlas(*playerAtlasTex, playerAtlasColumns);
    if (!playerUsingKenney) {
        *playerAtlasTex = MakePlayerRunAtlasFallback();
        playerAtlasColumns = 5U;
    }
    w.Assets().RegisterTexture(playerAtlasTex, "afire/plat/player_atlas");

    auto gemTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("PlatGem"));
    const bool gemUsingKenney = TryLoadKenneyGemCollectible(*gemTex);
    if (!gemUsingKenney) {
        *gemTex = MakeGemTextureFallback();
        gemTex->GetName() = Afire::Utf8String("PlatGemFallback");
    }
    w.Assets().RegisterTexture(gemTex, "afire/plat/gem_collectible");

    auto enemyBuilt = Afire::DemoAssets::BuildPlatformerEnemyAtlas();
    const std::uint32_t enemyAtlasColumns = enemyBuilt.columns;
    w.Assets().RegisterTexture(
            Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(enemyBuilt.texture)),
            "afire/plat/enemy_atlas");

    auto playerBulletTex =
            Afire::MakeShared<Afire::Texture2D>(Afire::DemoAssets::MakePlayerBulletTextureFallback());
    auto enemyBulletTex =
            Afire::MakeShared<Afire::Texture2D>(Afire::DemoAssets::MakeEnemyBulletTextureFallback());
    w.Assets().RegisterTexture(playerBulletTex, "afire/plat/player_bullet");
    w.Assets().RegisterTexture(enemyBulletTex, "afire/plat/enemy_bullet");
    w.Assets().RegisterTexture(MakeHudWhitePixel(), "afire/plat/hud_white");
    w.Assets().RegisterTexture(MakeSkyGradient(), "afire/plat/bg_sky");
    w.Assets().RegisterTexture(MakeHillSilhouette(true), "afire/plat/bg_mountains");
    w.Assets().RegisterTexture(MakeHillSilhouette(false), "afire/plat/bg_hills");
    w.Assets().RegisterTexture(MakeCloudBlob(), "afire/plat/bg_cloud");
    w.Assets().RegisterTexture(MakeGoalFlag(), "afire/plat/goal_flag");

    FillAssetsInfo(
            outInfo,
            platformUsingKenney,
            playerUsingKenney,
            gemUsingKenney,
            playerAtlasColumns,
            enemyAtlasColumns);
    return 1;
}

void afire_platformer2d_kenney_tile_uv(const std::uint32_t tileOneBased, AfireVector4* outUvRect) {
    if (outUvRect == nullptr) {
        return;
    }
    const Afire::Vector4 uv = KenneySimplifiedPlatformerTileUv(tileOneBased);
    outUvRect->x = uv.x;
    outUvRect->y = uv.y;
    outUvRect->z = uv.z;
    outUvRect->w = uv.w;
}

}  // extern "C"

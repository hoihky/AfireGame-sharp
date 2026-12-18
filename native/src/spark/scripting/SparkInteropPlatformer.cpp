#include "spark/scripting/SparkInterop.h"
#include "spark/scripting/SparkInteropInternal.hpp"

#include "spark/config.hpp"
#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/demo/DemoAssetLoad.hpp"
#include "spark/demo/Platformer2DDemo_detail.hpp"
#include "spark/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/texture/Texture2D.hpp"
#include "spark/ui/text/Font.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Spark::Scripting;

namespace {

[[nodiscard]] bool TryMountUiFont(Spark::GameWorld& world) {
    if (world.GetUiFont()) {
        return true;
    }
    constexpr float kUiFontEmPx = 42.0F;
    auto uiFont = Spark::MakeShared<Spark::Font>();
    bool fontOk = uiFont->TryLoadTrueTypeFromFile(SPARK_UI_FONT_PATH, kUiFontEmPx);
    if (!fontOk) {
        Spark::Utf8String buildTree(SPARK_BUILD_ASSETS_DIR);
        buildTree.AppendUtf8("/fonts/Roboto-Regular.ttf");
        fontOk = uiFont->TryLoadTrueTypeFromFile(buildTree.CStr(), kUiFontEmPx);
    }
    if (!fontOk) {
        Spark::Utf8String srcTree(SPARK_ASSETS_DIR);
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
    auto uiBold = Spark::MakeShared<Spark::Font>();
    bool boldOk = uiBold->TryLoadTrueTypeFromFile(SPARK_UI_BOLD_FONT_PATH, kUiFontEmPx);
    if (!boldOk) {
        Spark::Utf8String boldBuild(SPARK_BUILD_ASSETS_DIR);
        boldBuild.AppendUtf8("/fonts/Roboto-Bold.ttf");
        boldOk = uiBold->TryLoadTrueTypeFromFile(boldBuild.CStr(), kUiFontEmPx);
    }
    if (!boldOk) {
        Spark::Utf8String boldSrc(SPARK_ASSETS_DIR);
        boldSrc.AppendUtf8("/fonts/Roboto-Bold.ttf");
        boldOk = uiBold->TryLoadTrueTypeFromFile(boldSrc.CStr(), kUiFontEmPx);
    }
    if (boldOk) {
        world.SetUiBoldFont(uiBold);
    }
    return true;
}

void FillAssetsInfo(
        SparkPlatformer2DAssetsInfo* out,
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

Spark::SharedPtr<Spark::Texture2D> MakeHudWhitePixel() {
    Spark::Texture2D tex(Spark::Utf8String("PlatHudWhitePixel"));
    Spark::Array<std::uint8_t> px;
    px.Resize(4U);
    px[0] = 255;
    px[1] = 255;
    px[2] = 255;
    px[3] = 255;
    tex.SetPixels(1U, 1U, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeSkyGradient() {
    constexpr std::uint32_t kW = 4U;
    constexpr std::uint32_t kH = 128U;
    Spark::Texture2D tex(Spark::Utf8String("PlatBgSky"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(kH - 1U);
        const float powT = std::pow(t, 1.35F);
        const Spark::Vector3 top{0.10F, 0.16F, 0.42F};
        const Spark::Vector3 horizon{0.98F, 0.58F, 0.34F};
        const Spark::Vector3 rgb{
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
    tex.SetPixels(kW, kH, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeHillSilhouette(const bool farLayer) {
    constexpr std::uint32_t kW = 256U;
    constexpr std::uint32_t kH = 64U;
    Spark::Texture2D tex(Spark::Utf8String(farLayer ? "PlatBgMountains" : "PlatBgHills"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    const Spark::Vector3 hillRgb =
            farLayer ? Spark::Vector3{0.18F, 0.22F, 0.34F} : Spark::Vector3{0.12F, 0.34F, 0.28F};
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
    tex.SetPixels(kW, kH, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeCloudBlob() {
    constexpr std::uint32_t kN = 48U;
    Spark::Texture2D tex(Spark::Utf8String("PlatBgCloud"));
    Spark::Array<std::uint8_t> px;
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
    tex.SetPixels(kN, kN, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeGoalFlag() {
    constexpr std::uint32_t kW = 24U;
    constexpr std::uint32_t kH = 40U;
    Spark::Texture2D tex(Spark::Utf8String("PlatGoalFlag"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        for (std::uint32_t x = 0; x < kW; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(kW);
            const float ny = static_cast<float>(y) / static_cast<float>(kH);
            bool inside = false;
            Spark::Vector3 rgb{0.0F, 0.0F, 0.0F};
            if (nx < 0.12F && ny > 0.05F) {
                inside = true;
                rgb = {0.42F, 0.30F, 0.18F};
            } else if (nx >= 0.12F && ny > 0.55F) {
                const int stripe = static_cast<int>((nx - 0.12F) * 14.0F) % 2;
                inside = true;
                rgb = stripe == 0 ? Spark::Vector3{0.95F, 0.18F, 0.22F} : Spark::Vector3{0.98F, 0.96F, 0.92F};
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
    tex.SetPixels(kW, kH, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

}  // namespace

extern "C" {

int spark_world_mount_platformer_ui_font(SparkGameWorld* world) {
    if (world == nullptr) {
        return 0;
    }
    return TryMountUiFont(*reinterpret_cast<Spark::GameWorld*>(world)) ? 1 : 0;
}

int spark_world_register_platformer2d_demo_textures(
        SparkGameWorld* world,
        SparkPlatformer2DAssetsInfo* outInfo) {
    if (world == nullptr) {
        return 0;
    }
    auto& w = *reinterpret_cast<Spark::GameWorld*>(world);

    auto platformTilesTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("PlatTilesheet"));
    const bool platformUsingKenney = TryLoadKenneySimplifiedPlatformerTilesheet(*platformTilesTex);
    if (!platformUsingKenney) {
        *platformTilesTex = Spark::Texture2D::CreateCheckerboard(
                256,
                32,
                Spark::Vector3{0.42F, 0.36F, 0.30F},
                Spark::Vector3{0.18F, 0.52F, 0.34F});
        platformTilesTex->GetName() = Spark::Utf8String("PlatCheckerFallback");
    }
    w.Assets().RegisterTexture(platformTilesTex, "spark/plat/kenney_simplified_tilesheet");

    auto playerAtlasTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("PlatPlayerAtlas"));
    std::uint32_t playerAtlasColumns = 5U;
    const bool playerUsingKenney = TryBuildKenneyPlayerAtlas(*playerAtlasTex, playerAtlasColumns);
    if (!playerUsingKenney) {
        *playerAtlasTex = MakePlayerRunAtlasFallback();
        playerAtlasColumns = 5U;
    }
    w.Assets().RegisterTexture(playerAtlasTex, "spark/plat/player_atlas");

    auto gemTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("PlatGem"));
    const bool gemUsingKenney = TryLoadKenneyGemCollectible(*gemTex);
    if (!gemUsingKenney) {
        *gemTex = MakeGemTextureFallback();
        gemTex->GetName() = Spark::Utf8String("PlatGemFallback");
    }
    w.Assets().RegisterTexture(gemTex, "spark/plat/gem_collectible");

    auto enemyBuilt = Spark::DemoAssets::BuildPlatformerEnemyAtlas();
    const std::uint32_t enemyAtlasColumns = enemyBuilt.columns;
    w.Assets().RegisterTexture(
            Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(enemyBuilt.texture)),
            "spark/plat/enemy_atlas");

    auto playerBulletTex =
            Spark::MakeShared<Spark::Texture2D>(Spark::DemoAssets::MakePlayerBulletTextureFallback());
    auto enemyBulletTex =
            Spark::MakeShared<Spark::Texture2D>(Spark::DemoAssets::MakeEnemyBulletTextureFallback());
    w.Assets().RegisterTexture(playerBulletTex, "spark/plat/player_bullet");
    w.Assets().RegisterTexture(enemyBulletTex, "spark/plat/enemy_bullet");
    w.Assets().RegisterTexture(MakeHudWhitePixel(), "spark/plat/hud_white");
    w.Assets().RegisterTexture(MakeSkyGradient(), "spark/plat/bg_sky");
    w.Assets().RegisterTexture(MakeHillSilhouette(true), "spark/plat/bg_mountains");
    w.Assets().RegisterTexture(MakeHillSilhouette(false), "spark/plat/bg_hills");
    w.Assets().RegisterTexture(MakeCloudBlob(), "spark/plat/bg_cloud");
    w.Assets().RegisterTexture(MakeGoalFlag(), "spark/plat/goal_flag");

    FillAssetsInfo(
            outInfo,
            platformUsingKenney,
            playerUsingKenney,
            gemUsingKenney,
            playerAtlasColumns,
            enemyAtlasColumns);
    return 1;
}

void spark_platformer2d_kenney_tile_uv(const std::uint32_t tileOneBased, SparkVector4* outUvRect) {
    if (outUvRect == nullptr) {
        return;
    }
    const Spark::Vector4 uv = KenneySimplifiedPlatformerTileUv(tileOneBased);
    outUvRect->x = uv.x;
    outUvRect->y = uv.y;
    outUvRect->z = uv.z;
    outUvRect->w = uv.w;
}

}  // extern "C"

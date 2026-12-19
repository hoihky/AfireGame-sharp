#include "spark/scripting/SparkInterop.h"
#include "spark/scripting/SparkInteropInternal.hpp"

#include "spark/config.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/demo/DemoAssetLoad.hpp"
#include "spark/render/scene/SceneGroundExtent.hpp"
#include "spark/scene/assets/gltf/GltfAssetBindings.hpp"
#include "spark/scene/assets/GameWorldAssetCache.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/texture/Texture2D.hpp"

#include <algorithm>
#include <cstring>

using namespace Spark::Scripting;

namespace {

Spark::GameObject* ToObject(SparkGameObject* object) noexcept {
    return reinterpret_cast<Spark::GameObject*>(object);
}

Spark::GameWorld* ToWorld(SparkGameWorld* world) noexcept {
    return reinterpret_cast<Spark::GameWorld*>(world);
}

[[nodiscard]] bool CopyUtf8Label(const Spark::Utf8String& label, char* outLabel, const int labelCap) noexcept {
    if (outLabel == nullptr || labelCap <= 0) {
        return false;
    }
    const char* src = label.CStr();
    if (src == nullptr) {
        outLabel[0] = '\0';
        return true;
    }
    std::strncpy(outLabel, src, static_cast<std::size_t>(labelCap - 1));
    outLabel[labelCap - 1] = '\0';
    return true;
}

[[nodiscard]] bool CopyUtf8Key(const char* key, char* outKey, const int keyCap) noexcept {
    if (outKey == nullptr || keyCap <= 0 || key == nullptr) {
        return false;
    }
    std::strncpy(outKey, key, static_cast<std::size_t>(keyCap - 1));
    outKey[keyCap - 1] = '\0';
    return true;
}

bool TryLoadSkyHdrTexture(
        Spark::GameWorld& w,
        Spark::SharedPtr<Spark::Texture2D>& outTex,
        Spark::Utf8String& outLabel) {
    Spark::Texture2D decoded;
    if (Spark::Texture2D::TryLoadFromFile(SPARK_SKY_TEXTURE_PATH, decoded)) {
        outTex = Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(decoded));
        w.Assets().RegisterTexture(outTex, "spark/demo/sky_equirect");
        outLabel = Spark::Utf8String("HDR (build default)");
        return true;
    }

    static constexpr const char* kRelativeHdrPaths[] = {
            "/textures/sky/venice_sunset_1k.hdr",
            "/textures/sky/studio_small_08_1k.hdr",
            "/textures/sky/equirect_sky_1k.hdr",
    };
    static constexpr const char* kLabels[] = {
            "venice_sunset_1k",
            "studio_small_08_1k",
            "equirect_sky_1k",
    };
    static constexpr const char* kRoots[] = {SPARK_ASSETS_DIR, SPARK_BUILD_ASSETS_DIR, "assets", nullptr};

    for (std::size_t pi = 0; pi < sizeof(kRelativeHdrPaths) / sizeof(kRelativeHdrPaths[0]); ++pi) {
        for (std::size_t ri = 0; kRoots[ri] != nullptr; ++ri) {
            Spark::Utf8String path(kRoots[ri]);
            path.AppendUtf8(kRelativeHdrPaths[pi]);
            if (Spark::Texture2D::TryLoadFromFile(path.CStr(), decoded)) {
                outTex = Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(decoded));
                w.Assets().RegisterTexture(outTex, "spark/demo/sky_equirect");
                outLabel = Spark::Utf8String(kLabels[pi]);
                return true;
            }
        }
    }
    return false;
}

}  // namespace

extern "C" {

int spark_world_register_three_d_demo_textures(
        SparkGameWorld* world,
        char* outBrickTextureKey,
        const int brickKeyCap) {
    if (world == nullptr) {
        return 0;
    }
    Spark::GameWorld& w = *ToWorld(world);

    auto checkerTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("DemoGroundTex"));
    if (!Spark::DemoAssets::TryLoadGroundDirtTexture(*checkerTex)) {
        *checkerTex = Spark::Texture2D::CreateCheckerboard(
                256,
                32,
                Spark::Vector3{0.92F, 0.86F, 0.72F},
                Spark::Vector3{0.25F, 0.35F, 0.55F});
        checkerTex->GetName() = Spark::Utf8String("DemoCheckerFallback");
    }
    w.Assets().RegisterTexture(checkerTex, "spark/demo/checker");

    auto brickTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("BrickPattern"));
    const char* brickKey = "spark/demo/brick_fallback";
    if (!Spark::DemoAssets::TryLoadBrickTexture(*brickTex)) {
        *brickTex = Spark::Texture2D::CreateBrickPattern(256, 256);
        w.Assets().RegisterTexture(brickTex, "spark/demo/brick_fallback");
    } else {
        w.Assets().RegisterTexture(brickTex, "spark/demo/bricks");
        brickKey = "spark/demo/bricks";
    }

    static_cast<void>(CopyUtf8Key(brickKey, outBrickTextureKey, brickKeyCap));
    return 1;
}

int spark_world_register_sky_demo_ground(
        SparkGameWorld* world,
        char* outTextureKey,
        const int textureKeyCap,
        float* outRoughness) {
    if (world == nullptr || outRoughness == nullptr) {
        return 0;
    }
    Spark::GameWorld& w = *ToWorld(world);

    auto groundDiffTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("SkyDemoGroundDiffuse"));
    const char* textureKey = "spark/demo/ground_baked";
    if (Spark::DemoAssets::TryLoadTerrainDemoSoilTexture(*groundDiffTex)) {
        w.Assets().RegisterTexture(groundDiffTex, "spark/demo/ground_soil");
        textureKey = "spark/demo/ground_soil";
        *outRoughness = 0.93F;
    } else {
        const Spark::DemoAssets::RandomSoilGroundResult baked =
                Spark::DemoAssets::BuildJitteredSoilWithGrassPatchesTexture(768U, 0x5F3759DFU);
        *groundDiffTex = Spark::MoveTemp(baked.texture);
        w.Assets().RegisterTexture(groundDiffTex, "spark/demo/ground_baked");
        *outRoughness = 0.91F;
    }

    const float groundWorldSpan =
            Spark::DemoAssets::ProceduralTextureSpanWorldUnits(Spark::kSceneGroundHalfExtent);
    auto groundAsset = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String("SkyDemoGround"));
    *groundAsset = Spark::Mesh::CreateGroundPlane(Spark::kSceneGroundHalfExtent, groundWorldSpan);
    w.Assets().RegisterMesh(groundAsset, "spark/demo/ground");

    static_cast<void>(CopyUtf8Key(textureKey, outTextureKey, textureKeyCap));
    return 1;
}

int spark_demo_try_register_sky_hdr(SparkGameWorld* world, char* outLabel, const int labelCap) {
    if (world == nullptr) {
        return 0;
    }
    Spark::GameWorld& w = *ToWorld(world);
    auto skyEquirectTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("SkyEquirect"));
    Spark::Utf8String label;
    if (!TryLoadSkyHdrTexture(w, skyEquirectTex, label)) {
        return 0;
    }
    static_cast<void>(CopyUtf8Label(label, outLabel, labelCap));
    return 1;
}

int spark_gltf_try_measure_rigid_layout(
        SparkGameWorld* world,
        const char* gltfPath,
        const float targetMaxExtent,
        const float defaultUniformScale,
        float* outUniformScale,
        float* outBoundsMinY) {
    if (world == nullptr || gltfPath == nullptr || outUniformScale == nullptr || outBoundsMinY == nullptr) {
        return 0;
    }
    Spark::GltfAsset asset{};
    if (!ToWorld(world)->Assets().AwaitGltf(gltfPath, asset) || !asset.mesh) {
        return 0;
    }

    float uniformScale = defaultUniformScale;
    Spark::Vector3 boundsMin{};
    Spark::Vector3 boundsMax{};
    if (asset.mesh->TryComputeAxisAlignedBounds(boundsMin, boundsMax)) {
        const float dx = boundsMax.x - boundsMin.x;
        const float dy = boundsMax.y - boundsMin.y;
        const float dz = boundsMax.z - boundsMin.z;
        const float maxExt = std::max({dx, dy, dz});
        if (maxExt > 1.0e-4F) {
            uniformScale = targetMaxExtent / maxExt;
        }
        *outBoundsMinY = boundsMin.y;
    } else {
        *outBoundsMinY = 0.0F;
    }
    *outUniformScale = uniformScale;
    return 1;
}

int spark_object_bind_rigid_gltf_mesh(
        SparkGameObject* object,
        SparkGameWorld* world,
        const char* gltfPath) {
    if (object == nullptr || world == nullptr || gltfPath == nullptr) {
        return 0;
    }
    Spark::GltfAsset asset{};
    if (!ToWorld(world)->Assets().AwaitGltf(gltfPath, asset) || !asset.mesh) {
        return 0;
    }
    Spark::GltfAssetBinder::BindRigidMesh(
            *ToObject(object),
            asset,
            Spark::SceneMeshSlot::Custom,
            Spark::Vector3{1.0F, 1.0F, 1.0F},
            gltfPath);
    return 1;
}

int spark_object_bind_skinned_gltf_mesh(
        SparkGameObject* object,
        SparkGameWorld* world,
        const char* gltfPath) {
    if (object == nullptr || world == nullptr || gltfPath == nullptr) {
        return 0;
    }
    const Spark::SkinnedGltfAsset asset = ToWorld(world)->Assets().LoadSkinnedGltf(gltfPath);
    if (!asset.mesh) {
        return 0;
    }
    Spark::GltfAssetBinder::BindSkinnedMesh(
            *ToObject(object), asset, Spark::Vector3{1.0F, 1.0F, 1.0F}, gltfPath);
    return 1;
}

int spark_world_register_rgba8_texture(
        SparkGameWorld* world,
        const char* cacheKey,
        const uint32_t width,
        const uint32_t height,
        const uint8_t* rgba,
        const uint32_t byteCount,
        const int nearestFilter) {
    if (world == nullptr || cacheKey == nullptr || rgba == nullptr || width == 0U || height == 0U) {
        return 0;
    }
    const std::uint64_t expected =
            static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height) * 4ULL;
    if (static_cast<std::uint64_t>(byteCount) < expected) {
        return 0;
    }
    Spark::Texture2D tex{Spark::Utf8String(cacheKey)};
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(expected));
    std::memcpy(px.GetData(), rgba, static_cast<std::size_t>(expected));
    tex.SetPixels(width, height, Spark::MoveTemp(px));
    if (nearestFilter != 0) {
        tex.SetSceneUploadNearest(true);
    }
    auto shared = Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
    ToWorld(world)->Assets().RegisterTexture(shared, cacheKey);
    return 1;
}

int spark_world_register_tetris2d_block_atlas(SparkGameWorld* world, const char* cacheKey) {
    if (world == nullptr || cacheKey == nullptr) {
        return 0;
    }
    constexpr std::uint32_t tw = 16;
    constexpr std::uint32_t au = 4;
    constexpr std::uint32_t av = 2;
    constexpr std::uint32_t w = au * tw;
    constexpr std::uint32_t h = av * tw;
    Spark::Texture2D tex(Spark::Utf8String("TetrisBlockAtlas"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4U);
    const Spark::Vector3 palette[8] = {
            {0.12F, 0.12F, 0.14F},
            {0.15F, 0.92F, 0.95F},
            {0.98F, 0.92F, 0.22F},
            {0.72F, 0.28F, 0.95F},
            {0.25F, 0.95F, 0.35F},
            {0.95F, 0.28F, 0.28F},
            {0.28F, 0.38F, 0.98F},
            {0.98F, 0.62F, 0.22F},
    };
    for (std::uint32_t ty = 0; ty < av; ++ty) {
        for (std::uint32_t tx = 0; tx < au; ++tx) {
            const std::uint32_t id = ty * au + tx;
            const Spark::Vector3& c = palette[std::min<std::uint32_t>(id, 7U)];
            for (std::uint32_t py = 0; py < tw; ++py) {
                for (std::uint32_t px0 = 0; px0 < tw; ++px0) {
                    const std::uint32_t gx = tx * tw + px0;
                    const std::uint32_t gy = ty * tw + py;
                    const std::size_t di = (static_cast<std::size_t>(gy) * w + gx) * 4U;
                    const float edge =
                            (px0 < 2U || py < 2U) ? 1.18F : (px0 >= tw - 2U || py >= tw - 2U) ? 0.72F : 1.0F;
                    px[di] = static_cast<std::uint8_t>(std::min(255.0F, c.x * edge * 255.0F));
                    px[di + 1U] = static_cast<std::uint8_t>(std::min(255.0F, c.y * edge * 255.0F));
                    px[di + 2U] = static_cast<std::uint8_t>(std::min(255.0F, c.z * edge * 255.0F));
                    px[di + 3U] = 255;
                }
            }
        }
    }
    tex.SetPixels(w, h, Spark::MoveTemp(px));
    tex.SetSceneUploadNearest(true);
    auto shared = Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
    ToWorld(world)->Assets().RegisterTexture(shared, cacheKey);
    return 1;
}

int spark_world_register_connect3_gem_atlas(SparkGameWorld* world, const char* cacheKey) {
    if (world == nullptr || cacheKey == nullptr) {
        return 0;
    }
    constexpr std::uint32_t tw = 64;
    constexpr std::uint32_t au = 3;
    constexpr std::uint32_t av = 2;
    constexpr std::uint32_t w = au * tw;
    constexpr std::uint32_t h = av * tw;
    Spark::Texture2D tex(Spark::Utf8String("Connect3GemAtlas"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4U);
    const Spark::Vector3 palette[6] = {
            {0.98F, 0.28F, 0.42F},
            {0.22F, 0.68F, 1.0F},
            {0.34F, 0.95F, 0.42F},
            {1.0F, 0.82F, 0.18F},
            {0.78F, 0.34F, 0.98F},
            {1.0F, 0.48F, 0.22F},
    };
    const Spark::Vector3 deep[6] = {
            {0.42F, 0.05F, 0.12F},
            {0.04F, 0.18F, 0.42F},
            {0.05F, 0.28F, 0.08F},
            {0.38F, 0.24F, 0.02F},
            {0.22F, 0.05F, 0.38F},
            {0.42F, 0.12F, 0.03F},
    };
    for (std::uint32_t ty = 0; ty < av; ++ty) {
        for (std::uint32_t tx = 0; tx < au; ++tx) {
            const std::uint32_t id = ty * au + tx;
            const Spark::Vector3 c = (id < 6U) ? palette[id] : Spark::Vector3{0.15F, 0.16F, 0.18F};
            const Spark::Vector3 d = (id < 6U) ? deep[id] : Spark::Vector3{0.05F, 0.05F, 0.06F};
            for (std::uint32_t py = 0; py < tw; ++py) {
                for (std::uint32_t px0 = 0; px0 < tw; ++px0) {
                    const float fx = (static_cast<float>(px0) + 0.5F) / static_cast<float>(tw) - 0.5F;
                    const float fy = (static_cast<float>(py) + 0.5F) / static_cast<float>(tw) - 0.5F;
                    const float r = std::sqrt(fx * fx + fy * fy);
                    constexpr float kGemRadius = 0.475F;
                    constexpr float kEdgeSoft = 0.014F;
                    Spark::Vector3 out = d;
                    float alpha = 0.0F;
                    if (r <= kGemRadius + kEdgeSoft) {
                        alpha = 1.0F;
                        if (r > kGemRadius - kEdgeSoft) {
                            alpha = std::clamp((kGemRadius + kEdgeSoft - r) / (2.0F * kEdgeSoft), 0.0F, 1.0F);
                        }
                        const float shade = std::clamp(0.55F + 0.55F * (-fx * 0.6F + fy * 0.75F), 0.35F, 1.15F);
                        out = {d.x + (c.x - d.x) * shade, d.y + (c.y - d.y) * shade, d.z + (c.z - d.z) * shade};
                    }
                    const std::uint32_t gx = tx * tw + px0;
                    const std::uint32_t gy = ty * tw + py;
                    const std::size_t di = (static_cast<std::size_t>(gy) * w + gx) * 4U;
                    px[di] = static_cast<std::uint8_t>(std::min(255.0F, out.x * 255.0F));
                    px[di + 1U] = static_cast<std::uint8_t>(std::min(255.0F, out.y * 255.0F));
                    px[di + 2U] = static_cast<std::uint8_t>(std::min(255.0F, out.z * 255.0F));
                    px[di + 3U] = static_cast<std::uint8_t>(std::min(255.0F, alpha * 255.0F));
                }
            }
        }
    }
    tex.SetPixels(w, h, Spark::MoveTemp(px));
    tex.SetSceneUploadNearest(true);
    auto shared = Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
    ToWorld(world)->Assets().RegisterTexture(shared, cacheKey);
    return 1;
}

int spark_world_register_space_invaders2d_art(
        SparkGameWorld* world,
        SparkSpaceInvaders2DArtInfo* outInfo) {
    if (world == nullptr) {
        return 0;
    }
    Spark::GameWorld& w = *ToWorld(world);
    int usingShips = 0;
    int usingProjectiles = 0;

    auto shipsTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("SpaceInvadersShips"));
    if (Spark::DemoAssets::TryLoadSpaceShooterShips(*shipsTex)) {
        usingShips = 1;
        shipsTex->SetSceneUploadNearest(true);
    } else {
        *shipsTex = Spark::Texture2D::CreateCheckerboard(
                32, 8, Spark::Vector3{0.35F, 0.92F, 0.42F}, Spark::Vector3{0.78F, 0.38F, 0.95F});
        shipsTex->GetName() = Spark::Utf8String("SpaceInvadersShipsFallback");
        shipsTex->SetSceneUploadNearest(true);
    }
    w.Assets().RegisterTexture(shipsTex, "spark/spaceinv/ships");

    auto projectilesTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("SpaceInvadersProjectiles"));
    if (Spark::DemoAssets::TryLoadSpaceShooterProjectiles(*projectilesTex)) {
        usingProjectiles = 1;
        projectilesTex->SetSceneUploadNearest(true);
    } else {
        projectilesTex = shipsTex;
    }
    w.Assets().RegisterTexture(projectilesTex, "spark/spaceinv/projectiles");

    auto fxTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("SpaceInvadersFx"));
    *fxTex = Spark::Texture2D::CreateCheckerboard(
            32, 16, Spark::Vector3{0.98F, 0.92F, 0.28F}, Spark::Vector3{1.0F, 0.45F, 0.18F});
    fxTex->SetSceneUploadNearest(true);
    w.Assets().RegisterTexture(fxTex, "spark/spaceinv/fx");

    if (outInfo != nullptr) {
        outInfo->usingBundledShipArt = usingShips;
        outInfo->usingBundledProjectileArt = usingProjectiles;
        outInfo->shipCols = 10U;
        outInfo->shipRows = 10U;
        outInfo->projectileCols = 6U;
        outInfo->projectileRows = 10U;
    }
    return 1;
}

}  // extern "C"

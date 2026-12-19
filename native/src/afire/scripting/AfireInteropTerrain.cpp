#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/TerrainComponent.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/TerrainGeneratorSettings.hpp"
#include "afire/scene/submit/SceneSubmit.hpp"
#include "afire/scene/texture/Texture2D.hpp"

using namespace Afire::Scripting;

namespace {

Afire::GameObject* ToObject(AfireGameObject* object) noexcept {
    return reinterpret_cast<Afire::GameObject*>(object);
}

Afire::GameWorld* ToWorld(AfireGameWorld* world) noexcept {
    return reinterpret_cast<Afire::GameWorld*>(world);
}

Afire::TerrainComponent* ToTerrain(AfireGameComponent* component) noexcept {
    return AsComponent<Afire::TerrainComponent>(component, Afire::ComponentKind::Terrain);
}

}  // namespace

extern "C" {

int afire_world_register_terrain_demo_ground(AfireGameWorld* world) {
    if (world == nullptr) {
        return 0;
    }
    Afire::GameWorld& w = *ToWorld(world);
    auto groundTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("TerrainGround"));
    if (!Afire::DemoAssets::TryLoadTerrainDemoSoilTexture(*groundTex)) {
        *groundTex = Afire::Texture2D::CreateVariedSoilGroundPattern(1024, 1024);
    }
    w.Assets().RegisterTexture(groundTex, "afire/terrain/ground");
    return 1;
}

AfireGameComponent* afire_object_add_terrain_with_settings(
        AfireGameObject* object,
        const AfireTerrainGeneratorSettings* settings,
        const AfireVector3* meshAlbedoRgb) {
    if (object == nullptr || settings == nullptr || meshAlbedoRgb == nullptr) {
        return nullptr;
    }
    Afire::TerrainGeneratorSettings ts{};
    ts.subdivX = settings->subdivX;
    ts.subdivZ = settings->subdivZ;
    ts.halfExtentX = settings->halfExtentX;
    ts.halfExtentZ = settings->halfExtentZ;
    ts.heightScale = settings->heightScale;
    ts.noiseScale = settings->noiseScale;
    ts.octaves = settings->octaves;
    ts.persistence = settings->persistence;
    ts.lacunarity = settings->lacunarity;
    ts.seed = settings->seed;
    ts.worldUnitsPerTextureRepeat = settings->worldUnitsPerTextureRepeat;
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::TerrainComponent>(
            ts, ToVector3(*meshAlbedoRgb)));
}

void afire_terrain_reset_heights_to_procedural(
        AfireGameComponent* terrain,
        AfireGameObject* owner) {
    if (terrain == nullptr || owner == nullptr) {
        return;
    }
    Afire::TerrainComponent* t = ToTerrain(terrain);
    if (t != nullptr) {
        t->ResetHeightsToProcedural(*ToObject(owner));
    }
}

void afire_terrain_apply_island_falloff(
        AfireGameComponent* terrain,
        AfireGameObject* owner,
        float innerRadius,
        float outerRadius,
        float seabedY) {
    if (terrain == nullptr || owner == nullptr) {
        return;
    }
    Afire::TerrainComponent* t = ToTerrain(terrain);
    if (t != nullptr) {
        t->ApplyIslandFalloff(*ToObject(owner), innerRadius, outerRadius, seabedY);
    }
}

int afire_terrain_try_sample_height_world(
        AfireGameComponent* terrain,
        AfireGameObject* owner,
        float worldX,
        float worldZ,
        float* outHeightY) {
    if (terrain == nullptr || owner == nullptr || outHeightY == nullptr) {
        return 0;
    }
    Afire::TerrainComponent* t = ToTerrain(terrain);
    if (t == nullptr) {
        return 0;
    }
    float y = 0.0F;
    if (!t->TrySampleHeightWorld(*ToObject(owner), worldX, worldZ, y)) {
        return 0;
    }
    *outHeightY = y;
    return 1;
}

int afire_terrain_try_raycast_world(
        AfireGameComponent* terrain,
        AfireGameObject* owner,
        const AfireVector3* rayOriginWorld,
        const AfireVector3* rayDirWorld,
        const float maxDistance,
        AfireVector3* outHitWorld) {
    if (terrain == nullptr || owner == nullptr || rayOriginWorld == nullptr || rayDirWorld == nullptr ||
        outHitWorld == nullptr) {
        return 0;
    }
    Afire::TerrainComponent* t = ToTerrain(terrain);
    if (t == nullptr) {
        return 0;
    }
    Afire::Vector3 hit{};
    if (!t->TryRaycastWorld(
                *ToObject(owner),
                ToVector3(*rayOriginWorld),
                ToVector3(*rayDirWorld),
                maxDistance,
                hit)) {
        return 0;
    }
    *outHitWorld = FromVector3(hit);
    return 1;
}

int afire_demo_terrain_screen_to_world_ray(
        const int fbW,
        const int fbH,
        const float px,
        const float py,
        const AfireMatrix4* invViewProj,
        AfireVector3* outOrigin,
        AfireVector3* outDir) {
    if (invViewProj == nullptr || outOrigin == nullptr || outDir == nullptr) {
        return 0;
    }
    Afire::Vector3 ro{};
    Afire::Vector3 rd{};
    if (!Afire::TerrainScreenToWorldRay(fbW, fbH, px, py, ToMatrix4(*invViewProj), ro, rd)) {
        return 0;
    }
    *outOrigin = FromVector3(ro);
    *outDir = FromVector3(rd);
    return 1;
}

void afire_scene_submit_terrain_demo_from_world(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireVector3* lightDirectionWorld,
        const AfireVector3* lightColor,
        const float lightIntensity,
        const AfireVector3* ambientColor,
        const int enableParticles,
        const AfireVector3* particleCameraRight,
        const AfireVector3* particleCameraUp,
        const float sceneTimeSeconds,
        const AfireSpriteSortMode spriteSortMode,
        const int ssaoEnabled) {
    if (world == nullptr || context == nullptr || viewProjection == nullptr || cameraPositionWorld == nullptr ||
        lightDirectionWorld == nullptr || lightColor == nullptr || ambientColor == nullptr ||
        particleCameraRight == nullptr || particleCameraUp == nullptr) {
        return;
    }
    Afire::SceneRenderParams params{};
    Afire::FillStandardLitSceneFromWorld(
            *ToWorld(world),
            *reinterpret_cast<Afire::IEngineContext*>(context),
            ToMatrix4(*viewProjection),
            ToVector3(*cameraPositionWorld),
            ToVector3(*lightDirectionWorld),
            ToVector3(*lightColor),
            lightIntensity,
            ToVector3(*ambientColor),
            enableParticles != 0,
            ToVector3(*particleCameraRight),
            ToVector3(*particleCameraUp),
            sceneTimeSeconds,
            params,
            static_cast<Afire::SceneSpriteSortMode>(static_cast<std::uint8_t>(spriteSortMode)));
    params.lightingProfile = Afire::SceneLightingProfile::Outdoor;
    params.useTimeOfDay = true;
    params.timeOfDay = 0.48F;
    params.shadowCascadeFar = 900.0F;
    params.worldClearColorEnabled = true;
    params.worldClearColor = {0.42F, 0.62F, 0.92F};
    params.ssaoEnabled = ssaoEnabled != 0;
    params.Sanitize();
    reinterpret_cast<Afire::IEngineContext*>(context)->SetSceneRenderParams(params);
}

}  // extern "C"

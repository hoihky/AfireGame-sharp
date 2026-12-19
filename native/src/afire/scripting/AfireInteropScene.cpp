#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/ai/AiSubsystem.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/IInput.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/ui/runtime/UiScene.hpp"
#include "afire/render/platform/Window.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"
#include "afire/scene/submit/SceneSubmit.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/physics/3d/CharacterController3D.hpp"

using namespace Afire::Scripting;

namespace {

Afire::FrameTiming ToCppTiming(const AfireFrameTiming& t) {
    return {
            .deltaTimeSeconds = t.deltaTimeSeconds,
            .totalTimeSeconds = t.totalTimeSeconds,
            .frameIndex = t.frameIndex,
    };
}

Afire::SceneSpriteSortMode ToCppSortMode(const AfireSpriteSortMode mode) {
    return static_cast<Afire::SceneSpriteSortMode>(static_cast<std::uint8_t>(mode));
}

Afire::LitSceneSubmitOptions ToCppLitOptions(
        const AfireLitSceneSubmitOptions& in,
        Afire::IEngineContext* context) {
    Afire::LitSceneSubmitOptions out{};
    out.lightDirectionWorld = ToVector3(in.lightDirectionWorld);
    out.lightColor = ToVector3(in.lightColor);
    out.lightIntensity = in.lightIntensity;
    out.ambientColor = ToVector3(in.ambientColor);
    out.enableParticles = in.enableParticles != 0;
    out.particleCameraRight = ToVector3(in.particleCameraRight);
    out.particleCameraUp = ToVector3(in.particleCameraUp);
    out.sceneTimeSeconds = in.sceneTimeSeconds;
    out.spriteSortMode = ToCppSortMode(in.spriteSortMode);
    if (in.useSceneFrustumCulling != 0 && context != nullptr) {
        out.sceneForCulling = context->TryGetScene();
    }
    return out;
}

void FromLitCameraParams(
        const Afire::SceneRenderParams& params,
        AfireMatrix4* outViewProjection,
        AfireVector3* outCameraPositionWorld,
        AfireVector3* outParticleCameraRight,
        AfireVector3* outParticleCameraUp) {
    if (outViewProjection != nullptr) {
        *outViewProjection = FromMatrix4(params.viewProjection);
    }
    if (outCameraPositionWorld != nullptr) {
        *outCameraPositionWorld = FromVector3(params.cameraPositionWorld);
    }
    if (outParticleCameraRight != nullptr) {
        *outParticleCameraRight = FromVector3(params.particleCameraRight);
    }
    if (outParticleCameraUp != nullptr) {
        *outParticleCameraUp = FromVector3(params.particleCameraUp);
    }
}

}  // namespace

extern "C" {

void afire_world_simulate_game_ai(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        AfireEngineContext* context) {
    if (world == nullptr || timing == nullptr || context == nullptr) {
        return;
    }
    Afire::AiSubsystem::RunFrame(
            *reinterpret_cast<Afire::GameWorld*>(world),
            ToCppTiming(*timing),
            *reinterpret_cast<Afire::IEngineContext*>(context));
}

void afire_world_physics_simulate_2d(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        const AfirePhysicsWorld2DSettings* settings) {
    if (world == nullptr || timing == nullptr) {
        return;
    }
    Afire::PhysicsWorld2DSettings cpp{};
    if (settings != nullptr) {
        cpp.gravityY = settings->gravityY;
        cpp.maxFallSpeed = settings->maxFallSpeed;
        cpp.resolveDynamicVsDynamic = settings->resolveDynamicVsDynamic != 0;
    }
    Afire::PhysicsSubsystem physics{};
    physics.GetWorld2D().SetSettings(cpp);
    physics.Simulate2D(*reinterpret_cast<Afire::GameWorld*>(world), ToCppTiming(*timing));
}

void afire_world_physics_simulate_3d(AfireGameWorld* world, const AfireFrameTiming* timing) {
    if (world == nullptr || timing == nullptr) {
        return;
    }
    Afire::PhysicsSubsystem physics{};
    physics.Simulate3D(*reinterpret_cast<Afire::GameWorld*>(world), ToCppTiming(*timing));
}

void afire_world_simulate_character_controllers_3d(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        const AfireCharacterController3DSettings* settings) {
    if (world == nullptr || timing == nullptr) {
        return;
    }
    Afire::CharacterController3DSettings cpp{};
    if (settings != nullptr) {
        cpp.gravityY = settings->gravityY;
        cpp.maxFallSpeed = settings->maxFallSpeed;
        cpp.slideIterations = settings->slideIterations;
        cpp.sweepBinaryIterations = settings->sweepBinaryIterations;
        cpp.broadPhaseCellSize = settings->broadPhaseCellSize;
    }
    Afire::SimulateCharacterControllers3D(
            *reinterpret_cast<Afire::GameWorld*>(world),
            ToCppTiming(*timing),
            cpp);
}

int afire_world_load_gltf(AfireGameWorld* world, const char* path) {
    if (world == nullptr || path == nullptr) {
        return 0;
    }
    auto* cppWorld = reinterpret_cast<Afire::GameWorld*>(world);
    Afire::GltfAsset asset{};
    return cppWorld->Assets().AwaitGltf(path, asset) ? 1 : 0;
}

int afire_world_load_skinned_gltf(AfireGameWorld* world, const char* path) {
    if (world == nullptr || path == nullptr) {
        return 0;
    }
    auto* cppWorld = reinterpret_cast<Afire::GameWorld*>(world);
    Afire::SkinnedGltfAsset asset{};
    return cppWorld->Assets().AwaitSkinnedGltf(path, asset) ? 1 : 0;
}

int afire_world_load_texture(AfireGameWorld* world, const char* path) {
    if (world == nullptr || path == nullptr) {
        return 0;
    }
    return reinterpret_cast<Afire::GameWorld*>(world)->Assets().LoadTexture(path) ? 1 : 0;
}

void afire_world_pump_assets(AfireGameWorld* world) {
    if (world == nullptr) {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->Assets().Pump();
}

int afire_world_is_gltf_ready(AfireGameWorld* world, const char* path) {
    if (world == nullptr || path == nullptr) {
        return 0;
    }
    return reinterpret_cast<Afire::GameWorld*>(world)->Assets().IsGltfReady(path) ? 1 : 0;
}

int afire_world_is_skinned_gltf_ready(AfireGameWorld* world, const char* path) {
    if (world == nullptr || path == nullptr) {
        return 0;
    }
    return reinterpret_cast<Afire::GameWorld*>(world)->Assets().IsSkinnedGltfReady(path) ? 1 : 0;
}

std::uint32_t afire_world_get_pending_asset_load_count(AfireGameWorld* world) {
    if (world == nullptr) {
        return 0;
    }
    return static_cast<std::uint32_t>(
            reinterpret_cast<Afire::GameWorld*>(world)->Assets().PendingLoadCount());
}

int afire_world_register_sky_sphere_mesh(
        AfireGameWorld* world,
        const char* cacheKey,
        const float radius,
        const int latitudeSegments,
        const int longitudeSegments) {
    if (world == nullptr || cacheKey == nullptr || cacheKey[0] == '\0') {
        return 0;
    }
    if (latitudeSegments < 2 || longitudeSegments < 3) {
        return 0;
    }
    auto* cppWorld = reinterpret_cast<Afire::GameWorld*>(world);
    Afire::SharedPtr<Afire::Mesh> skyMesh =
            Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("ScriptSkySphere"));
    *skyMesh = Afire::Mesh::CreateSkySphere(radius, latitudeSegments, longitudeSegments);
    cppWorld->Assets().RegisterMesh(skyMesh, cacheKey);
    return 1;
}

int afire_world_register_texture_from_file(
        AfireGameWorld* world,
        const char* filePath,
        const char* cacheKey) {
    if (world == nullptr || filePath == nullptr || filePath[0] == '\0' || cacheKey == nullptr ||
        cacheKey[0] == '\0') {
        return 0;
    }
    Afire::Texture2D decoded{};
    if (!Afire::Texture2D::TryLoadFromFile(filePath, decoded)) {
        return 0;
    }
    auto shared = Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(decoded));
    reinterpret_cast<Afire::GameWorld*>(world)->Assets().RegisterTexture(shared, cacheKey);
    reinterpret_cast<Afire::GameWorld*>(world)->Assets().RegisterTexture(shared, filePath);
    return 1;
}

int afire_world_register_checkerboard_texture(
        AfireGameWorld* world,
        const char* cacheKey,
        const uint32_t size,
        const uint32_t tilePixels,
        const AfireVector3* colorA,
        const AfireVector3* colorB) {
    if (world == nullptr || cacheKey == nullptr || colorA == nullptr || colorB == nullptr) {
        return 0;
    }
    Afire::Texture2D tex = Afire::Texture2D::CreateCheckerboard(
            size,
            tilePixels,
            ToVector3(*colorA),
            ToVector3(*colorB));
    auto shared = Afire::MakeShared<Afire::Texture2D>(std::move(tex));
  reinterpret_cast<Afire::GameWorld*>(world)->Assets().RegisterTexture(shared, cacheKey);
    return 1;
}

void afire_scene_fill_standard_lit_from_world(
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
        void* outParams,
        const std::uint32_t outParamsByteSize,
        const AfireSpriteSortMode spriteSortMode) {
    if (world == nullptr || context == nullptr || viewProjection == nullptr || cameraPositionWorld == nullptr ||
        lightDirectionWorld == nullptr || lightColor == nullptr || ambientColor == nullptr ||
        particleCameraRight == nullptr || particleCameraUp == nullptr || outParams == nullptr) {
        return;
    }
    if (outParamsByteSize != sizeof(Afire::SceneRenderParams)) {
        return;
    }
    auto& params = *static_cast<Afire::SceneRenderParams*>(outParams);
    Afire::FillStandardLitSceneFromWorld(
            *reinterpret_cast<Afire::GameWorld*>(world),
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
            ToCppSortMode(spriteSortMode));
}

void afire_scene_submit_standard_lit_from_world(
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
            *reinterpret_cast<Afire::GameWorld*>(world),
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
            ToCppSortMode(spriteSortMode));
    params.ssaoEnabled = ssaoEnabled != 0;
    params.Sanitize();
    reinterpret_cast<Afire::IEngineContext*>(context)->SetSceneRenderParams(params);
}

void afire_scene_fill_standard_lit_from_world_options(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireLitSceneSubmitOptions* options,
        void* outParams,
        const std::uint32_t outParamsByteSize) {
    if (world == nullptr || context == nullptr || viewProjection == nullptr || cameraPositionWorld == nullptr ||
        options == nullptr || outParams == nullptr) {
        return;
    }
    if (outParamsByteSize != sizeof(Afire::SceneRenderParams)) {
        return;
    }
    auto& params = *static_cast<Afire::SceneRenderParams*>(outParams);
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    Afire::LitSceneSubmitOptions cppOpts = ToCppLitOptions(*options, ctx);
    Afire::FillStandardLitSceneFromWorld(
            *reinterpret_cast<Afire::GameWorld*>(world),
            *ctx,
            ToMatrix4(*viewProjection),
            ToVector3(*cameraPositionWorld),
            cppOpts,
            params);
}

void afire_scene_submit_standard_lit_from_world_options(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireLitSceneSubmitOptions* options,
        const int ssaoEnabled) {
    if (world == nullptr || context == nullptr || viewProjection == nullptr || cameraPositionWorld == nullptr ||
        options == nullptr) {
        return;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    Afire::LitSceneSubmitOptions cppOpts = ToCppLitOptions(*options, ctx);
    Afire::SceneRenderParams params{};
    Afire::FillStandardLitSceneFromWorld(
            *reinterpret_cast<Afire::GameWorld*>(world),
            *ctx,
            ToMatrix4(*viewProjection),
            ToVector3(*cameraPositionWorld),
            cppOpts,
            params);
    params.ssaoEnabled = ssaoEnabled != 0;
    params.Sanitize();
    ctx->SetSceneRenderParams(params);
}

int afire_scene_try_resolve_lit_camera(
        const AfireGameWorld* world,
        const int framebufferWidth,
        const int framebufferHeight,
        AfireMatrix4* outViewProjection,
        AfireVector3* outCameraPositionWorld,
        AfireVector3* outParticleCameraRight,
        AfireVector3* outParticleCameraUp) {
    if (world == nullptr || outViewProjection == nullptr || outCameraPositionWorld == nullptr) {
        return 0;
    }
    Afire::SceneRenderParams scratch{};
    if (!Afire::TryFillSceneCameraFromWorld(
                *reinterpret_cast<const Afire::GameWorld*>(world),
                static_cast<float>(framebufferWidth),
                static_cast<float>(framebufferHeight),
                scratch)) {
        return 0;
    }
    FromLitCameraParams(scratch, outViewProjection, outCameraPositionWorld, outParticleCameraRight, outParticleCameraUp);
    return 1;
}

int afire_scene_submit_standard_lit_with_camera(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireLitSceneSubmitOptions* options,
        const int ssaoEnabled) {
    if (world == nullptr || context == nullptr || options == nullptr) {
        return 0;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    int fbW = 0;
    int fbH = 0;
    ctx->GetFramebufferSize(fbW, fbH);
    if (fbW <= 0) {
        fbW = 1;
    }
    if (fbH <= 0) {
        fbH = 1;
    }
    Afire::SceneRenderParams params{};
    if (!Afire::TryFillSceneCameraFromWorld(
                *reinterpret_cast<Afire::GameWorld*>(world),
                static_cast<float>(fbW),
                static_cast<float>(fbH),
                params)) {
        return 0;
    }
    Afire::LitSceneSubmitOptions cppOpts = ToCppLitOptions(*options, ctx);
    if (cppOpts.enableParticles) {
        cppOpts.particleCameraRight = params.particleCameraRight;
        cppOpts.particleCameraUp = params.particleCameraUp;
    }
    Afire::FillStandardLitSceneFromWorld(
            *reinterpret_cast<Afire::GameWorld*>(world),
            *ctx,
            params.viewProjection,
            params.cameraPositionWorld,
            cppOpts,
            params);
    params.ssaoEnabled = ssaoEnabled != 0;
    params.Sanitize();
    ctx->SetSceneRenderParams(params);
    return 1;
}

void afire_ui_process_canvases_input(
        AfireGameWorld* world,
        AfireInput* input,
        const int framebufferWidth,
        const int framebufferHeight) {
    if (world == nullptr || input == nullptr) {
        return;
    }
    Afire::ProcessUiCanvasesInput(
            *reinterpret_cast<Afire::GameWorld*>(world),
            *reinterpret_cast<Afire::IInput*>(input),
            framebufferWidth,
            framebufferHeight);
}

void afire_ui_paint_canvases(
        AfireGameWorld* world,
        void* params,
        const std::uint32_t paramsByteSize,
        const int framebufferWidth,
        const int framebufferHeight) {
    if (world == nullptr || params == nullptr || paramsByteSize != sizeof(Afire::SceneRenderParams)) {
        return;
    }
    Afire::PaintUiCanvases(
            *reinterpret_cast<Afire::GameWorld*>(world),
            *static_cast<Afire::SceneRenderParams*>(params),
            framebufferWidth,
            framebufferHeight);
}

int afire_ui_consumes_game_pointer(void) {
    return Afire::UiConsumesGamePointer() ? 1 : 0;
}

void afire_context_process_ui_input(AfireEngineContext* context) {
    if (context == nullptr) {
        return;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    Afire::Scene* scene = ctx->TryGetScene();
    if (scene == nullptr) {
        return;
    }
    int w = 0;
    int h = 0;
    ctx->GetFramebufferSize(w, h);
    float sx = 1.0F;
    float sy = 1.0F;
    ctx->GetWindow().GetContentScale(sx, sy);
    Afire::ProcessUiCanvasesInput(*scene, ctx->GetInput(), w, h, sx, sy);
}

}  // extern "C"

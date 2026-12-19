#include "spark/scripting/SparkInterop.h"

#include "spark/audio/SoundEngine.hpp"
#include "spark/audio/SoundFileLoader.hpp"
#include "spark/audio/SoundSubsystem.hpp"
#include "spark/scene/vfx/VfxSubsystemProcess.hpp"
#include "spark/ecs/GameComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/engine/FrameTiming.hpp"
#include "spark/engine/IEngineContext.hpp"
#include "spark/engine/IInput.hpp"
#include "spark/engine/IRenderFrame.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/ecs/GameObjectQuery.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/world/WorldQuery.hpp"
#include "spark/scene/core/Scene.hpp"
#include "spark/render/platform/Window.hpp"

#include <GLFW/glfw3.h>
#include <cstring>

namespace {

Spark::FrameTiming ToCpp(const SparkFrameTiming& t) {
    return Spark::FrameTiming{
            .deltaTimeSeconds = t.deltaTimeSeconds,
            .totalTimeSeconds = t.totalTimeSeconds,
            .frameIndex = t.frameIndex,
    };
}

Spark::ComponentKind ToCpp(SparkComponentKind k) {
    return static_cast<Spark::ComponentKind>(static_cast<std::uint32_t>(k));
}

Spark::GameObjectQueryFilter ToCppQueryFilter(const SparkGameObjectQueryFilter* filter) {
    Spark::GameObjectQueryFilter out{};
    if (filter == nullptr) {
        return out;
    }
    out.includeInactive = filter->includeInactive != 0;
    out.rootsOnly = filter->rootsOnly != 0;
    out.sceneInstanceId = filter->sceneInstanceId;
    out.tagEquals = filter->tagEquals;
    out.requiredComponent = ToCpp(filter->requiredComponent);
    return out;
}

std::uint32_t CopyQueryResultToBuffer(
        const Spark::GameObjectQueryResult& result,
        SparkGameObject** outObjects,
        const std::uint32_t capacity) {
    const std::uint32_t total = static_cast<std::uint32_t>(result.GetSize());
    if (outObjects == nullptr || capacity == 0) {
        return total;
    }
    const std::uint32_t copy = total < capacity ? total : capacity;
    for (std::uint32_t i = 0; i < copy; ++i) {
        outObjects[i] = reinterpret_cast<SparkGameObject*>(result[i]);
    }
    return total;
}

}  // namespace

extern "C" {

void spark_context_get_framebuffer_size(
        const SparkEngineContext* context,
        int* outWidth,
        int* outHeight) {
    if (context == nullptr || outWidth == nullptr || outHeight == nullptr) {
        return;
    }
    const auto* ctx = reinterpret_cast<const Spark::IEngineContext*>(context);
    ctx->GetFramebufferSize(*outWidth, *outHeight);
}

SparkInput* spark_context_get_input(SparkEngineContext* context) {
    if (context == nullptr) {
        return nullptr;
    }
    auto* ctx = reinterpret_cast<Spark::IEngineContext*>(context);
    return reinterpret_cast<SparkInput*>(&ctx->GetInput());
}

SparkScene* spark_context_try_get_scene(SparkEngineContext* context) {
    if (context == nullptr) {
        return nullptr;
    }
    auto* ctx = reinterpret_cast<Spark::IEngineContext*>(context);
    Spark::Scene* scene = ctx->TryGetScene();
    return reinterpret_cast<SparkScene*>(scene);
}

void spark_context_request_window_close(SparkEngineContext* context) {
    if (context == nullptr) {
        return;
    }
    auto* ctx = reinterpret_cast<Spark::IEngineContext*>(context);
    glfwSetWindowShouldClose(ctx->GetWindow().Handle(), GLFW_TRUE);
}

int spark_context_try_set_background_music(
        SparkEngineContext* context,
        const char* assetPathUtf8,
        float volume,
        int loop) {
    if (context == nullptr || assetPathUtf8 == nullptr || assetPathUtf8[0] == '\0') {
        return 0;
    }
    auto* ctx = reinterpret_cast<Spark::IEngineContext*>(context);
    Spark::SoundEngine* audio = ctx->TryGetSoundEngine();
    if (audio == nullptr) {
        return 0;
    }
    Spark::SharedPtr<Spark::SoundClip> clip = Spark::TryLoadSoundClipFromBundledAsset(assetPathUtf8);
    if (!clip) {
        return 0;
    }
    audio->SetBackgroundMusic(clip, volume, loop != 0);
    return 1;
}

void spark_context_clear_background_music(SparkEngineContext* context) {
    if (context == nullptr) {
        return;
    }
    auto* ctx = reinterpret_cast<Spark::IEngineContext*>(context);
    Spark::SoundEngine* audio = ctx->TryGetSoundEngine();
    if (audio != nullptr) {
        audio->ClearBackgroundMusic();
    }
}

void spark_context_set_scene_render_params(
        SparkEngineContext* context,
        const void* params,
        std::uint32_t paramsByteSize) {
    if (context == nullptr || params == nullptr) {
        return;
    }
    if (paramsByteSize != sizeof(Spark::SceneRenderParams)) {
        return;
    }
    auto* ctx = reinterpret_cast<Spark::IEngineContext*>(context);
    const auto* p = static_cast<const Spark::SceneRenderParams*>(params);
    ctx->SetSceneRenderParams(*p);
}

int spark_input_is_key_down(const SparkInput* input, int keyCode) {
    if (input == nullptr) {
        return 0;
    }
    const auto* in = reinterpret_cast<const Spark::IInput*>(input);
    return in->IsKeyDown(keyCode) ? 1 : 0;
}

int spark_input_is_key_pressed_this_frame(const SparkInput* input, int keyCode) {
    if (input == nullptr) {
        return 0;
    }
    const auto* in = reinterpret_cast<const Spark::IInput*>(input);
    return in->IsKeyPressedThisFrame(keyCode) ? 1 : 0;
}

float spark_input_get_mouse_delta_x(const SparkInput* input) {
    if (input == nullptr) {
        return 0.0F;
    }
    return reinterpret_cast<const Spark::IInput*>(input)->GetMouseDeltaX();
}

float spark_input_get_mouse_delta_y(const SparkInput* input) {
    if (input == nullptr) {
        return 0.0F;
    }
    return reinterpret_cast<const Spark::IInput*>(input)->GetMouseDeltaY();
}

int spark_input_is_mouse_button_down(const SparkInput* input, int button) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Spark::IInput*>(input)->IsMouseButtonDown(button) ? 1 : 0;
}

int spark_input_is_mouse_button_pressed_this_frame(const SparkInput* input, int button) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Spark::IInput*>(input)->IsMouseButtonPressedThisFrame(button) ? 1 : 0;
}

int spark_input_is_mouse_button_released_this_frame(const SparkInput* input, int button) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Spark::IInput*>(input)->IsMouseButtonReleasedThisFrame(button) ? 1 : 0;
}

float spark_input_get_scroll_delta_y(const SparkInput* input) {
    if (input == nullptr) {
        return 0.0F;
    }
    return reinterpret_cast<const Spark::IInput*>(input)->GetScrollDeltaY();
}

void spark_input_get_cursor_framebuffer_pixels(
        const SparkInput* input,
        float* outX,
        float* outY,
        int drawableWidth,
        int drawableHeight) {
    if (input == nullptr || outX == nullptr || outY == nullptr) {
        return;
    }
    reinterpret_cast<const Spark::IInput*>(input)->GetCursorFramebufferPixels(
            *outX, *outY, drawableWidth, drawableHeight);
}

void spark_input_set_cursor_captured(SparkInput* input, int capture) {
    if (input == nullptr) {
        return;
    }
    reinterpret_cast<Spark::IInput*>(input)->SetCursorCaptured(capture != 0);
}

int spark_input_is_cursor_captured(const SparkInput* input) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Spark::IInput*>(input)->IsCursorCaptured() ? 1 : 0;
}

SparkGameWorld* spark_scene_get_world(SparkScene* scene) {
    if (scene == nullptr) {
        return nullptr;
    }
    auto* s = reinterpret_cast<Spark::Scene*>(scene);
    return reinterpret_cast<SparkGameWorld*>(&s->GetWorld());
}

void spark_world_update_game_objects(
        SparkGameWorld* world,
        const SparkFrameTiming* timing,
        SparkEngineContext* context) {
    if (world == nullptr || timing == nullptr || context == nullptr) {
        return;
    }
    auto* w = reinterpret_cast<Spark::GameWorld*>(world);
    auto* ctx = reinterpret_cast<Spark::IEngineContext*>(context);
    w->UpdateGameObjects(ToCpp(*timing), *ctx);
}

void spark_world_process_sound_cues(SparkGameWorld* world, SparkEngineContext* context) {
    if (world == nullptr || context == nullptr) {
        return;
    }
    Spark::SoundSubsystem::ProcessFrame(
            *reinterpret_cast<Spark::GameWorld*>(world),
            *reinterpret_cast<Spark::IEngineContext*>(context));
}

void spark_world_process_vfx(SparkGameWorld* world) {
    if (world == nullptr) {
        return;
    }
    Spark::ProcessVfx(*reinterpret_cast<Spark::GameWorld*>(world));
}

void spark_vfx_play(
        SparkGameWorld* world,
        const char* assetKeyOrBuiltin,
        const float worldX,
        const float worldY,
        const float worldZ) {
    if (world == nullptr || assetKeyOrBuiltin == nullptr || assetKeyOrBuiltin[0] == '\0') {
        return;
    }
    reinterpret_cast<Spark::GameWorld*>(world)->GetVfxSubsystem().Queue(
            assetKeyOrBuiltin,
            Spark::Vector3{worldX, worldY, worldZ});
}

SparkGameObject* spark_world_create_game_object(SparkGameWorld* world, const char* utf8Name) {
    if (world == nullptr) {
        return nullptr;
    }
    auto* w = reinterpret_cast<Spark::GameWorld*>(world);
    Spark::GameObject* object = w->CreateGameObject();
    if (object != nullptr && utf8Name != nullptr) {
        object->GetName() = Spark::Utf8String(utf8Name);
    }
    return reinterpret_cast<SparkGameObject*>(object);
}

void spark_world_destroy_game_object(SparkGameWorld* world, SparkGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return;
    }
    reinterpret_cast<Spark::GameWorld*>(world)->DestroyGameObject(
            reinterpret_cast<Spark::GameObject*>(object));
}

void spark_world_destroy_game_object_at_end_of_frame(SparkGameWorld* world, SparkGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return;
    }
    reinterpret_cast<Spark::GameWorld*>(world)->DestroyGameObjectAtEndOfFrame(
            reinterpret_cast<Spark::GameObject*>(object));
}

SparkGameObject* spark_world_try_get_game_object_by_id(SparkGameWorld* world, const std::uint64_t entityId) {
    if (world == nullptr) {
        return nullptr;
    }
    Spark::GameObject* object =
            reinterpret_cast<Spark::GameWorld*>(world)->TryGetGameObject(static_cast<Spark::EntityId>(entityId));
    return reinterpret_cast<SparkGameObject*>(object);
}

int spark_world_is_game_object_alive(SparkGameWorld* world, SparkGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return 0;
    }
    return reinterpret_cast<Spark::GameWorld*>(world)->IsGameObjectAlive(
                   reinterpret_cast<Spark::GameObject*>(object))
            ? 1
            : 0;
}

SparkGameObject* spark_world_find_game_object_with_tag(SparkGameWorld* world, const char* tag) {
    return spark_world_find_game_object_with_tag_ex(world, tag, 0);
}

SparkGameObject* spark_world_find_game_object_with_tag_ex(
        SparkGameWorld* world,
        const char* tag,
        const int includeInactive) {
    if (world == nullptr || tag == nullptr) {
        return nullptr;
    }
    Spark::GameObjectQueryFilter filter{};
    filter.includeInactive = includeInactive != 0;
    Spark::GameObject* found = reinterpret_cast<Spark::GameWorld*>(world)->FindGameObjectWithTag(tag, filter);
    return reinterpret_cast<SparkGameObject*>(found);
}

SparkGameObject* spark_world_find_game_object_by_name(
        SparkGameWorld* world,
        const char* utf8Name,
        const int includeInactive) {
    if (world == nullptr || utf8Name == nullptr) {
        return nullptr;
    }
    Spark::GameObjectQueryFilter filter{};
    filter.includeInactive = includeInactive != 0;
    Spark::GameObject* found =
            reinterpret_cast<Spark::GameWorld*>(world)->FindGameObjectByName(utf8Name, filter);
    return reinterpret_cast<SparkGameObject*>(found);
}

int spark_world_set_parent(
        SparkGameWorld* world,
        SparkGameObject* child,
        SparkGameObject* newParent) {
    if (world == nullptr || child == nullptr) {
        return 0;
    }
    Spark::GameObject* parent = newParent != nullptr ? reinterpret_cast<Spark::GameObject*>(newParent) : nullptr;
    return reinterpret_cast<Spark::GameWorld*>(world)->SetParent(reinterpret_cast<Spark::GameObject*>(child), parent)
            ? 1
            : 0;
}

void spark_world_destroy_game_object_immediate(SparkGameWorld* world, SparkGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return;
    }
    reinterpret_cast<Spark::GameWorld*>(world)->DestroyGameObjectImmediate(reinterpret_cast<Spark::GameObject*>(object));
}

std::uint32_t spark_world_query_collect_by_tag(
        SparkGameWorld* world,
        const char* tag,
        const int includeInactive,
        SparkGameObject** outObjects,
        const std::uint32_t capacity) {
    if (world == nullptr || tag == nullptr) {
        return 0;
    }
    SparkGameObjectQueryFilter filter{};
    filter.includeInactive = includeInactive;
    filter.tagEquals = tag;
    return spark_world_query_collect_filtered(world, &filter, outObjects, capacity);
}

std::uint32_t spark_world_query_collect_filtered(
        SparkGameWorld* world,
        const SparkGameObjectQueryFilter* filter,
        SparkGameObject** outObjects,
        const std::uint32_t capacity) {
    if (world == nullptr) {
        return 0;
    }
    auto& cppWorld = *reinterpret_cast<Spark::GameWorld*>(world);
    const Spark::WorldQuery query(cppWorld);
    Spark::GameObjectQueryResult result;
    query.CollectIntoFresh(result, ToCppQueryFilter(filter));
    return CopyQueryResultToBuffer(result, outObjects, capacity);
}

std::uint64_t spark_object_get_id(const SparkGameObject* object) {
    if (object == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Spark::GameObject*>(object)->GetId();
}

SparkGameComponent* spark_object_try_get_component_by_kind(SparkGameObject* object, SparkComponentKind kind) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<SparkGameComponent*>(
            reinterpret_cast<Spark::GameObject*>(object)->TryGetComponentByKind(ToCpp(kind)));
}

}  // extern "C"

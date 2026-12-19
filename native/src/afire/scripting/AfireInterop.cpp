#include "afire/scripting/AfireInterop.h"

#include "afire/audio/SoundEngine.hpp"
#include "afire/audio/SoundFileLoader.hpp"
#include "afire/audio/SoundSubsystem.hpp"
#include "afire/scene/vfx/VfxSubsystemProcess.hpp"
#include "afire/ecs/GameComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/IInput.hpp"
#include "afire/engine/IRenderFrame.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/ecs/GameObjectQuery.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/world/WorldQuery.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/render/platform/Window.hpp"

#include <GLFW/glfw3.h>
#include <cstring>

namespace {

Afire::FrameTiming ToCpp(const AfireFrameTiming& t) {
    return Afire::FrameTiming{
            .deltaTimeSeconds = t.deltaTimeSeconds,
            .totalTimeSeconds = t.totalTimeSeconds,
            .frameIndex = t.frameIndex,
    };
}

Afire::ComponentKind ToCpp(AfireComponentKind k) {
    return static_cast<Afire::ComponentKind>(static_cast<std::uint32_t>(k));
}

Afire::GameObjectQueryFilter ToCppQueryFilter(const AfireGameObjectQueryFilter* filter) {
    Afire::GameObjectQueryFilter out{};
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
        const Afire::GameObjectQueryResult& result,
        AfireGameObject** outObjects,
        const std::uint32_t capacity) {
    const std::uint32_t total = static_cast<std::uint32_t>(result.GetSize());
    if (outObjects == nullptr || capacity == 0) {
        return total;
    }
    const std::uint32_t copy = total < capacity ? total : capacity;
    for (std::uint32_t i = 0; i < copy; ++i) {
        outObjects[i] = reinterpret_cast<AfireGameObject*>(result[i]);
    }
    return total;
}

}  // namespace

extern "C" {

void afire_context_get_framebuffer_size(
        const AfireEngineContext* context,
        int* outWidth,
        int* outHeight) {
    if (context == nullptr || outWidth == nullptr || outHeight == nullptr) {
        return;
    }
    const auto* ctx = reinterpret_cast<const Afire::IEngineContext*>(context);
    ctx->GetFramebufferSize(*outWidth, *outHeight);
}

AfireInput* afire_context_get_input(AfireEngineContext* context) {
    if (context == nullptr) {
        return nullptr;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    return reinterpret_cast<AfireInput*>(&ctx->GetInput());
}

AfireScene* afire_context_try_get_scene(AfireEngineContext* context) {
    if (context == nullptr) {
        return nullptr;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    Afire::Scene* scene = ctx->TryGetScene();
    return reinterpret_cast<AfireScene*>(scene);
}

void afire_context_request_window_close(AfireEngineContext* context) {
    if (context == nullptr) {
        return;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    glfwSetWindowShouldClose(ctx->GetWindow().Handle(), GLFW_TRUE);
}

int afire_context_try_set_background_music(
        AfireEngineContext* context,
        const char* assetPathUtf8,
        float volume,
        int loop) {
    if (context == nullptr || assetPathUtf8 == nullptr || assetPathUtf8[0] == '\0') {
        return 0;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    Afire::SoundEngine* audio = ctx->TryGetSoundEngine();
    if (audio == nullptr) {
        return 0;
    }
    Afire::SharedPtr<Afire::SoundClip> clip = Afire::TryLoadSoundClipFromBundledAsset(assetPathUtf8);
    if (!clip) {
        return 0;
    }
    audio->SetBackgroundMusic(clip, volume, loop != 0);
    return 1;
}

void afire_context_clear_background_music(AfireEngineContext* context) {
    if (context == nullptr) {
        return;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    Afire::SoundEngine* audio = ctx->TryGetSoundEngine();
    if (audio != nullptr) {
        audio->ClearBackgroundMusic();
    }
}

void afire_context_set_scene_render_params(
        AfireEngineContext* context,
        const void* params,
        std::uint32_t paramsByteSize) {
    if (context == nullptr || params == nullptr) {
        return;
    }
    if (paramsByteSize != sizeof(Afire::SceneRenderParams)) {
        return;
    }
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    const auto* p = static_cast<const Afire::SceneRenderParams*>(params);
    ctx->SetSceneRenderParams(*p);
}

int afire_input_is_key_down(const AfireInput* input, int keyCode) {
    if (input == nullptr) {
        return 0;
    }
    const auto* in = reinterpret_cast<const Afire::IInput*>(input);
    return in->IsKeyDown(keyCode) ? 1 : 0;
}

int afire_input_is_key_pressed_this_frame(const AfireInput* input, int keyCode) {
    if (input == nullptr) {
        return 0;
    }
    const auto* in = reinterpret_cast<const Afire::IInput*>(input);
    return in->IsKeyPressedThisFrame(keyCode) ? 1 : 0;
}

float afire_input_get_mouse_delta_x(const AfireInput* input) {
    if (input == nullptr) {
        return 0.0F;
    }
    return reinterpret_cast<const Afire::IInput*>(input)->GetMouseDeltaX();
}

float afire_input_get_mouse_delta_y(const AfireInput* input) {
    if (input == nullptr) {
        return 0.0F;
    }
    return reinterpret_cast<const Afire::IInput*>(input)->GetMouseDeltaY();
}

int afire_input_is_mouse_button_down(const AfireInput* input, int button) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Afire::IInput*>(input)->IsMouseButtonDown(button) ? 1 : 0;
}

int afire_input_is_mouse_button_pressed_this_frame(const AfireInput* input, int button) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Afire::IInput*>(input)->IsMouseButtonPressedThisFrame(button) ? 1 : 0;
}

int afire_input_is_mouse_button_released_this_frame(const AfireInput* input, int button) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Afire::IInput*>(input)->IsMouseButtonReleasedThisFrame(button) ? 1 : 0;
}

float afire_input_get_scroll_delta_y(const AfireInput* input) {
    if (input == nullptr) {
        return 0.0F;
    }
    return reinterpret_cast<const Afire::IInput*>(input)->GetScrollDeltaY();
}

void afire_input_get_cursor_framebuffer_pixels(
        const AfireInput* input,
        float* outX,
        float* outY,
        int drawableWidth,
        int drawableHeight) {
    if (input == nullptr || outX == nullptr || outY == nullptr) {
        return;
    }
    reinterpret_cast<const Afire::IInput*>(input)->GetCursorFramebufferPixels(
            *outX, *outY, drawableWidth, drawableHeight);
}

void afire_input_set_cursor_captured(AfireInput* input, int capture) {
    if (input == nullptr) {
        return;
    }
    reinterpret_cast<Afire::IInput*>(input)->SetCursorCaptured(capture != 0);
}

int afire_input_is_cursor_captured(const AfireInput* input) {
    if (input == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Afire::IInput*>(input)->IsCursorCaptured() ? 1 : 0;
}

AfireGameWorld* afire_scene_get_world(AfireScene* scene) {
    if (scene == nullptr) {
        return nullptr;
    }
    auto* s = reinterpret_cast<Afire::Scene*>(scene);
    return reinterpret_cast<AfireGameWorld*>(&s->GetWorld());
}

void afire_world_update_game_objects(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        AfireEngineContext* context) {
    if (world == nullptr || timing == nullptr || context == nullptr) {
        return;
    }
    auto* w = reinterpret_cast<Afire::GameWorld*>(world);
    auto* ctx = reinterpret_cast<Afire::IEngineContext*>(context);
    w->UpdateGameObjects(ToCpp(*timing), *ctx);
}

void afire_world_process_sound_cues(AfireGameWorld* world, AfireEngineContext* context) {
    if (world == nullptr || context == nullptr) {
        return;
    }
    Afire::SoundSubsystem::ProcessFrame(
            *reinterpret_cast<Afire::GameWorld*>(world),
            *reinterpret_cast<Afire::IEngineContext*>(context));
}

void afire_world_process_vfx(AfireGameWorld* world) {
    if (world == nullptr) {
        return;
    }
    Afire::ProcessVfx(*reinterpret_cast<Afire::GameWorld*>(world));
}

void afire_vfx_play(
        AfireGameWorld* world,
        const char* assetKeyOrBuiltin,
        const float worldX,
        const float worldY,
        const float worldZ) {
    if (world == nullptr || assetKeyOrBuiltin == nullptr || assetKeyOrBuiltin[0] == '\0') {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->GetVfxSubsystem().Queue(
            assetKeyOrBuiltin,
            Afire::Vector3{worldX, worldY, worldZ});
}

AfireGameObject* afire_world_create_game_object(AfireGameWorld* world, const char* utf8Name) {
    if (world == nullptr) {
        return nullptr;
    }
    auto* w = reinterpret_cast<Afire::GameWorld*>(world);
    Afire::GameObject* object = w->CreateGameObject();
    if (object != nullptr && utf8Name != nullptr) {
        object->GetName() = Afire::Utf8String(utf8Name);
    }
    return reinterpret_cast<AfireGameObject*>(object);
}

void afire_world_destroy_game_object(AfireGameWorld* world, AfireGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->DestroyGameObject(
            reinterpret_cast<Afire::GameObject*>(object));
}

void afire_world_destroy_game_object_at_end_of_frame(AfireGameWorld* world, AfireGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->DestroyGameObjectAtEndOfFrame(
            reinterpret_cast<Afire::GameObject*>(object));
}

AfireGameObject* afire_world_try_get_game_object_by_id(AfireGameWorld* world, const std::uint64_t entityId) {
    if (world == nullptr) {
        return nullptr;
    }
    Afire::GameObject* object =
            reinterpret_cast<Afire::GameWorld*>(world)->TryGetGameObject(static_cast<Afire::EntityId>(entityId));
    return reinterpret_cast<AfireGameObject*>(object);
}

int afire_world_is_game_object_alive(AfireGameWorld* world, AfireGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return 0;
    }
    return reinterpret_cast<Afire::GameWorld*>(world)->IsGameObjectAlive(
                   reinterpret_cast<Afire::GameObject*>(object))
            ? 1
            : 0;
}

AfireGameObject* afire_world_find_game_object_with_tag(AfireGameWorld* world, const char* tag) {
    return afire_world_find_game_object_with_tag_ex(world, tag, 0);
}

AfireGameObject* afire_world_find_game_object_with_tag_ex(
        AfireGameWorld* world,
        const char* tag,
        const int includeInactive) {
    if (world == nullptr || tag == nullptr) {
        return nullptr;
    }
    Afire::GameObjectQueryFilter filter{};
    filter.includeInactive = includeInactive != 0;
    Afire::GameObject* found = reinterpret_cast<Afire::GameWorld*>(world)->FindGameObjectWithTag(tag, filter);
    return reinterpret_cast<AfireGameObject*>(found);
}

AfireGameObject* afire_world_find_game_object_by_name(
        AfireGameWorld* world,
        const char* utf8Name,
        const int includeInactive) {
    if (world == nullptr || utf8Name == nullptr) {
        return nullptr;
    }
    Afire::GameObjectQueryFilter filter{};
    filter.includeInactive = includeInactive != 0;
    Afire::GameObject* found =
            reinterpret_cast<Afire::GameWorld*>(world)->FindGameObjectByName(utf8Name, filter);
    return reinterpret_cast<AfireGameObject*>(found);
}

int afire_world_set_parent(
        AfireGameWorld* world,
        AfireGameObject* child,
        AfireGameObject* newParent) {
    if (world == nullptr || child == nullptr) {
        return 0;
    }
    Afire::GameObject* parent = newParent != nullptr ? reinterpret_cast<Afire::GameObject*>(newParent) : nullptr;
    return reinterpret_cast<Afire::GameWorld*>(world)->SetParent(reinterpret_cast<Afire::GameObject*>(child), parent)
            ? 1
            : 0;
}

void afire_world_destroy_game_object_immediate(AfireGameWorld* world, AfireGameObject* object) {
    if (world == nullptr || object == nullptr) {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->DestroyGameObjectImmediate(reinterpret_cast<Afire::GameObject*>(object));
}

std::uint32_t afire_world_query_collect_by_tag(
        AfireGameWorld* world,
        const char* tag,
        const int includeInactive,
        AfireGameObject** outObjects,
        const std::uint32_t capacity) {
    if (world == nullptr || tag == nullptr) {
        return 0;
    }
    AfireGameObjectQueryFilter filter{};
    filter.includeInactive = includeInactive;
    filter.tagEquals = tag;
    return afire_world_query_collect_filtered(world, &filter, outObjects, capacity);
}

std::uint32_t afire_world_query_collect_filtered(
        AfireGameWorld* world,
        const AfireGameObjectQueryFilter* filter,
        AfireGameObject** outObjects,
        const std::uint32_t capacity) {
    if (world == nullptr) {
        return 0;
    }
    auto& cppWorld = *reinterpret_cast<Afire::GameWorld*>(world);
    const Afire::WorldQuery query(cppWorld);
    Afire::GameObjectQueryResult result;
    query.CollectIntoFresh(result, ToCppQueryFilter(filter));
    return CopyQueryResultToBuffer(result, outObjects, capacity);
}

std::uint64_t afire_object_get_id(const AfireGameObject* object) {
    if (object == nullptr) {
        return 0;
    }
    return reinterpret_cast<const Afire::GameObject*>(object)->GetId();
}

AfireGameComponent* afire_object_try_get_component_by_kind(AfireGameObject* object, AfireComponentKind kind) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            reinterpret_cast<Afire::GameObject*>(object)->TryGetComponentByKind(ToCpp(kind)));
}

}  // extern "C"

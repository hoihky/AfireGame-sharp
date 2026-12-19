#pragma once

/**
 * Stable C ABI between native Afire and managed (CoreCLR) code.
 * ClangSharp parses this header to emit one-to-one C# types.
 * Regenerate bindings after changes: tools/generate-csharp-bindings.sh
 */

#include "afire/scripting/AfireInteropTypes.h"

#include <stddef.h>
#include <stdint.h>

/* ClangSharp does not model GCC visibility attributes — strip export macros when generating C#. */
#if defined(AFIRE_BINDINGS_GENERATION)
#define AFIRE_SCRIPT_API
#elif defined(_WIN32)
#if defined(AFIRE_INTEROP_EXPORTS)
#define AFIRE_SCRIPT_API __declspec(dllexport)
#else
#define AFIRE_SCRIPT_API __declspec(dllimport)
#endif
#else
#define AFIRE_SCRIPT_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* --- Opaque handles --- */
typedef struct AfireEngineContext AfireEngineContext;
typedef struct AfireScene AfireScene;
typedef struct AfireGameWorld AfireGameWorld;
typedef struct AfireGameObject AfireGameObject;
typedef struct AfireGameComponent AfireGameComponent;
typedef struct AfireSceneManager AfireSceneManager;
typedef struct AfireInput AfireInput;
typedef struct AfireRenderFrame AfireRenderFrame;

typedef struct AfireFrameTiming {
    float deltaTimeSeconds;
    float totalTimeSeconds;
    uint64_t frameIndex;
} AfireFrameTiming;

#include "afire/scripting/AfireInteropComponentKinds.h"

typedef void (*AfireGameOnAttachFn)(void* userData, AfireEngineContext* context);
typedef void (*AfireGameOnDetachFn)(void* userData);
typedef void (*AfireGameOnUpdateFn)(void* userData, const AfireFrameTiming* timing, AfireEngineContext* context);
typedef void (*AfireGameOnRenderFn)(void* userData, AfireRenderFrame* frame, AfireEngineContext* context);

typedef struct AfireManagedGameCallbacks {
    void* userData;
    AfireGameOnAttachFn onAttach;
    AfireGameOnDetachFn onDetach;
    AfireGameOnUpdateFn onUpdate;
    AfireGameOnRenderFn onRender;
} AfireManagedGameCallbacks;

typedef struct AfireHostApi {
    uint32_t structSize;
    int (*registerManagedGame)(const AfireManagedGameCallbacks* callbacks);
} AfireHostApi;

typedef int (*AfireScriptEntryInitializeFn)(const AfireHostApi* hostApi);

AFIRE_SCRIPT_API int afire_script_host_run(int argc, const char* const* argv);

/* --- Engine / context / input --- */
AFIRE_SCRIPT_API void afire_context_get_framebuffer_size(
        const AfireEngineContext* context,
        int* outWidth,
        int* outHeight);
AFIRE_SCRIPT_API AfireInput* afire_context_get_input(AfireEngineContext* context);
AFIRE_SCRIPT_API AfireScene* afire_context_try_get_scene(AfireEngineContext* context);
AFIRE_SCRIPT_API void afire_context_set_scene_render_params(
        AfireEngineContext* context,
        const void* params,
        uint32_t paramsByteSize);
AFIRE_SCRIPT_API void afire_context_process_ui_input(AfireEngineContext* context);
/** Requests application exit (same as GLFW close on the engine window). */
AFIRE_SCRIPT_API void afire_context_request_window_close(AfireEngineContext* context);

/**
 * Loads a bundled/relative audio asset and sets looping (or one-shot) background music.
 * @return 1 on success, 0 if context/engine/path failed.
 */
AFIRE_SCRIPT_API int afire_context_try_set_background_music(
        AfireEngineContext* context,
        const char* assetPathUtf8,
        float volume,
        int loop);
AFIRE_SCRIPT_API void afire_context_clear_background_music(AfireEngineContext* context);

AFIRE_SCRIPT_API int afire_input_is_key_down(const AfireInput* input, int keyCode);
AFIRE_SCRIPT_API int afire_input_is_key_pressed_this_frame(const AfireInput* input, int keyCode);
AFIRE_SCRIPT_API float afire_input_get_mouse_delta_x(const AfireInput* input);
AFIRE_SCRIPT_API float afire_input_get_mouse_delta_y(const AfireInput* input);
AFIRE_SCRIPT_API int afire_input_is_mouse_button_down(const AfireInput* input, int button);
AFIRE_SCRIPT_API int afire_input_is_mouse_button_pressed_this_frame(const AfireInput* input, int button);
AFIRE_SCRIPT_API int afire_input_is_mouse_button_released_this_frame(const AfireInput* input, int button);
AFIRE_SCRIPT_API float afire_input_get_scroll_delta_y(const AfireInput* input);
AFIRE_SCRIPT_API void afire_input_get_cursor_framebuffer_pixels(
        const AfireInput* input,
        float* outX,
        float* outY,
        int drawableWidth,
        int drawableHeight);
AFIRE_SCRIPT_API void afire_input_set_cursor_captured(AfireInput* input, int capture);
AFIRE_SCRIPT_API int afire_input_is_cursor_captured(const AfireInput* input);

/* --- Scene / world lifecycle --- */
AFIRE_SCRIPT_API AfireGameWorld* afire_scene_get_world(AfireScene* scene);
AFIRE_SCRIPT_API void afire_world_update_game_objects(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        AfireEngineContext* context);
AFIRE_SCRIPT_API void afire_world_process_sound_cues(AfireGameWorld* world, AfireEngineContext* context);
AFIRE_SCRIPT_API void afire_world_process_vfx(AfireGameWorld* world);
AFIRE_SCRIPT_API void afire_world_simulate_game_ai(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        AfireEngineContext* context);
AFIRE_SCRIPT_API void afire_world_physics_simulate_2d(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        const AfirePhysicsWorld2DSettings* settings);
AFIRE_SCRIPT_API void afire_world_physics_simulate_3d(AfireGameWorld* world, const AfireFrameTiming* timing);
AFIRE_SCRIPT_API void afire_world_simulate_character_controllers_3d(
        AfireGameWorld* world,
        const AfireFrameTiming* timing,
        const AfireCharacterController3DSettings* settings);

/** Post-physics gameplay flush (pickup deferred destroys). Call after <c>afire_world_physics_simulate_2d</c>. */
AFIRE_SCRIPT_API void afire_world_run_gameplay_slice(AfireGameWorld* world);
/** Same as <c>afire_world_run_gameplay_slice</c> (WorldGameplay::AfterPhysics2D). */
AFIRE_SCRIPT_API void afire_world_gameplay_after_physics_2d(AfireGameWorld* world);
/** Interact press for 2D/3D interactables (WorldGameplay::InteractPress). */
AFIRE_SCRIPT_API int afire_world_gameplay_interact_press(AfireGameWorld* world, AfireGameObject* instigator);
/** If @p pressed is non-zero, runs interact press (WorldGameplay::InteractIfPressed2D). */
AFIRE_SCRIPT_API void afire_world_gameplay_interact_if_pressed_2d(
        AfireGameWorld* world,
        AfireGameObject* instigator,
        int pressed);
/** Grid-nav pump (NavSubsystem::ProcessGridNav2D). Place before movement when not using full RunAi. */
AFIRE_SCRIPT_API void afire_world_process_grid_nav_2d(AfireGameWorld* world, float deltaTimeSeconds);

AFIRE_SCRIPT_API AfireGameObject* afire_world_create_game_object(AfireGameWorld* world, const char* utf8Name);
AFIRE_SCRIPT_API void afire_world_destroy_game_object(AfireGameWorld* world, AfireGameObject* object);
AFIRE_SCRIPT_API void afire_world_destroy_game_object_at_end_of_frame(
        AfireGameWorld* world,
        AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameObject* afire_world_try_get_game_object_by_id(AfireGameWorld* world, uint64_t entityId);
AFIRE_SCRIPT_API int afire_world_is_game_object_alive(AfireGameWorld* world, AfireGameObject* object);
AFIRE_SCRIPT_API int afire_world_load_gltf(AfireGameWorld* world, const char* path);
AFIRE_SCRIPT_API int afire_world_load_skinned_gltf(AfireGameWorld* world, const char* path);
AFIRE_SCRIPT_API int afire_world_load_texture(AfireGameWorld* world, const char* path);
/** Registers a sky-sphere mesh (radius 1) under @p cacheKey for use with MeshComponent::SetMeshByKey. */
AFIRE_SCRIPT_API int afire_world_register_sky_sphere_mesh(
        AfireGameWorld* world,
        const char* cacheKey,
        float radius,
        int latitudeSegments,
        int longitudeSegments);
/** Loads a texture file and registers it under @p cacheKey (also resolvable by @p filePath). */
AFIRE_SCRIPT_API int afire_world_register_texture_from_file(
        AfireGameWorld* world,
        const char* filePath,
        const char* cacheKey);
AFIRE_SCRIPT_API int afire_world_register_checkerboard_texture(
        AfireGameWorld* world,
        const char* cacheKey,
        uint32_t size,
        uint32_t tilePixels,
        const AfireVector3* colorA,
        const AfireVector3* colorB);

/** Registers an RGBA8 CPU texture under @p cacheKey (nearest-filtered for pixel art). */
AFIRE_SCRIPT_API int afire_world_register_rgba8_texture(
        AfireGameWorld* world,
        const char* cacheKey,
        uint32_t width,
        uint32_t height,
        const uint8_t* rgba,
        uint32_t byteCount,
        int nearestFilter);

/** Tetris block atlas (4×2 cells) under @p cacheKey — matches C++ <c>MakeTetrisBlockAtlas</c>. */
AFIRE_SCRIPT_API int afire_world_register_tetris2d_block_atlas(
        AfireGameWorld* world,
        const char* cacheKey);

/** Connect-3 gem atlas (3×2 cells) under @p cacheKey — matches C++ <c>MakeGemAtlas</c>. */
AFIRE_SCRIPT_API int afire_world_register_connect3_gem_atlas(
        AfireGameWorld* world,
        const char* cacheKey);

/**
 * Space Invaders ships/projectiles/fx textures (Kenney SpaceShooter when present).
 * Keys: <c>afire/spaceinv/ships</c>, <c>afire/spaceinv/projectiles</c>, <c>afire/spaceinv/fx</c>.
 */
AFIRE_SCRIPT_API int afire_world_register_space_invaders2d_art(
        AfireGameWorld* world,
        AfireSpaceInvaders2DArtInfo* outInfo);

/** Registers Kenney platformer tilesheet + player atlas (procedural fallbacks when PNGs are missing). */
AFIRE_SCRIPT_API int afire_world_register_platformer2d_demo_textures(
        AfireGameWorld* world,
        AfirePlatformer2DAssetsInfo* outInfo);

/** Mirrors <c>ThreeDDemo::Load</c> dirt + brick texture registration (<c>afire/demo/checker</c>, brick key out). */
AFIRE_SCRIPT_API int afire_world_register_three_d_demo_textures(
        AfireGameWorld* world,
        char* outBrickTextureKey,
        int brickKeyCap);

/** Mirrors <c>SkyDemo::Load</c> soil ground mesh + diffuse (<c>afire/demo/ground</c> + soil/baked key). */
AFIRE_SCRIPT_API int afire_world_register_sky_demo_ground(
        AfireGameWorld* world,
        char* outTextureKey,
        int textureKeyCap,
        float* outRoughness);

/** Mirrors <c>SkyDemo</c> HDR probe order (build default HDR, then asset fallbacks). */
AFIRE_SCRIPT_API int afire_demo_try_register_sky_hdr(AfireGameWorld* world, char* outLabel, int labelCap);

/** Bounds-based uniform scale like <c>ThreeDDemo::SpawnHero</c> / <c>SpawnChair</c>. */
AFIRE_SCRIPT_API int afire_gltf_try_measure_rigid_layout(
        AfireGameWorld* world,
        const char* gltfPath,
        float targetMaxExtent,
        float defaultUniformScale,
        float* outUniformScale,
        float* outBoundsMinY);

/** Full glTF PBR bind (<c>GltfAssetBinder::BindRigidMesh</c>). */
AFIRE_SCRIPT_API int afire_object_bind_rigid_gltf_mesh(
        AfireGameObject* object,
        AfireGameWorld* world,
        const char* gltfPath);

/** Full glTF PBR bind for skinned meshes (<c>GltfAssetBinder::BindSkinnedMesh</c>). */
AFIRE_SCRIPT_API int afire_object_bind_skinned_gltf_mesh(
        AfireGameObject* object,
        AfireGameWorld* world,
        const char* gltfPath);

/** Terrain demo — soil texture key <c>afire/terrain/ground</c>. */
AFIRE_SCRIPT_API int afire_world_register_terrain_demo_ground(AfireGameWorld* world);

AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_terrain_with_settings(
        AfireGameObject* object,
        const AfireTerrainGeneratorSettings* settings,
        const AfireVector3* meshAlbedoRgb);

AFIRE_SCRIPT_API void afire_terrain_reset_heights_to_procedural(
        AfireGameComponent* terrain,
        AfireGameObject* owner);

/** Island shoreline falloff (WaterLake / outdoor demos). */
AFIRE_SCRIPT_API void afire_terrain_apply_island_falloff(
        AfireGameComponent* terrain,
        AfireGameObject* owner,
        float innerRadius,
        float outerRadius,
        float seabedY);

AFIRE_SCRIPT_API int afire_terrain_try_sample_height_world(
        AfireGameComponent* terrain,
        AfireGameObject* owner,
        float worldX,
        float worldZ,
        float* outHeightY);

AFIRE_SCRIPT_API int afire_terrain_try_raycast_world(
        AfireGameComponent* terrain,
        AfireGameObject* owner,
        const AfireVector3* rayOriginWorld,
        const AfireVector3* rayDirWorld,
        float maxDistance,
        AfireVector3* outHitWorld);

AFIRE_SCRIPT_API int afire_demo_terrain_screen_to_world_ray(
        int fbW,
        int fbH,
        float px,
        float py,
        const AfireMatrix4* invViewProj,
        AfireVector3* outOrigin,
        AfireVector3* outDir);

AFIRE_SCRIPT_API void afire_scene_submit_terrain_demo_from_world(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireVector3* lightDirectionWorld,
        const AfireVector3* lightColor,
        float lightIntensity,
        const AfireVector3* ambientColor,
        int enableParticles,
        const AfireVector3* particleCameraRight,
        const AfireVector3* particleCameraUp,
        float sceneTimeSeconds,
        AfireSpriteSortMode spriteSortMode,
        int ssaoEnabled);
/** Loads Roboto UI fonts from build tree / assets/fonts (required for TextOverlay HUD). */
AFIRE_SCRIPT_API int afire_world_mount_platformer_ui_font(AfireGameWorld* world);
/** UV rect for Kenney simplified platformer tilesheet tile number (1-based pack index). */
AFIRE_SCRIPT_API void afire_platformer2d_kenney_tile_uv(uint32_t tileOneBased, AfireVector4* outUvRect);

/* --- Scene submit (mirrors SceneSubmit.hpp) --- */
AFIRE_SCRIPT_API void afire_scene_fill_standard_lit_from_world(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireVector3* lightDirectionWorld,
        const AfireVector3* lightColor,
        float lightIntensity,
        const AfireVector3* ambientColor,
        int enableParticles,
        const AfireVector3* particleCameraRight,
        const AfireVector3* particleCameraUp,
        float sceneTimeSeconds,
        void* outParams,
        uint32_t outParamsByteSize,
        AfireSpriteSortMode spriteSortMode);
AFIRE_SCRIPT_API void afire_scene_submit_standard_lit_from_world(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireVector3* lightDirectionWorld,
        const AfireVector3* lightColor,
        float lightIntensity,
        const AfireVector3* ambientColor,
        int enableParticles,
        const AfireVector3* particleCameraRight,
        const AfireVector3* particleCameraUp,
        float sceneTimeSeconds,
        AfireSpriteSortMode spriteSortMode,
        int ssaoEnabled);

/** Fill via <c>FillStandardLitSceneFromWorld</c> + <c>LitSceneSubmitOptions</c> (LitSceneSubmitter pipeline). */
AFIRE_SCRIPT_API void afire_scene_fill_standard_lit_from_world_options(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireLitSceneSubmitOptions* options,
        void* outParams,
        uint32_t outParamsByteSize);

/** Submit with options bundle; <c>ssaoEnabled</c> applied after fill. */
AFIRE_SCRIPT_API void afire_scene_submit_standard_lit_from_world_options(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireMatrix4* viewProjection,
        const AfireVector3* cameraPositionWorld,
        const AfireLitSceneSubmitOptions* options,
        int ssaoEnabled);

/**
 * Resolves main ECS camera into view/projection (mirrors <c>TryFillSceneCameraFromWorld</c>).
 * Returns 1 when an enabled camera exists.
 */
AFIRE_SCRIPT_API int afire_scene_try_resolve_lit_camera(
        const AfireGameWorld* world,
        int framebufferWidth,
        int framebufferHeight,
        AfireMatrix4* outViewProjection,
        AfireVector3* outCameraPositionWorld,
        AfireVector3* outParticleCameraRight,
        AfireVector3* outParticleCameraUp);

/**
 * Resolves camera from world, fills via <c>LitSceneSubmitOptions</c>, and submits.
 * Returns 1 on success (see <c>SubmitStandardLitSceneFromWorldWithCamera</c>).
 */
AFIRE_SCRIPT_API int afire_scene_submit_standard_lit_with_camera(
        AfireGameWorld* world,
        AfireEngineContext* context,
        const AfireLitSceneSubmitOptions* options,
        int ssaoEnabled);

/* --- UI (mirrors UiScene.hpp) --- */
AFIRE_SCRIPT_API void afire_ui_process_canvases_input(
        AfireGameWorld* world,
        AfireInput* input,
        int framebufferWidth,
        int framebufferHeight);
AFIRE_SCRIPT_API void afire_ui_paint_canvases(
        AfireGameWorld* world,
        void* params,
        uint32_t paramsByteSize,
        int framebufferWidth,
        int framebufferHeight);
AFIRE_SCRIPT_API int afire_ui_consumes_game_pointer(void);

/* --- Math (mirrors Matrix4 helpers) --- */
AFIRE_SCRIPT_API void afire_mat4_perspective_vulkan(
        AfireMatrix4* out,
        float verticalFovYRad,
        float aspect,
        float nearZ,
        float farZ);
AFIRE_SCRIPT_API void afire_mat4_orthographic_vulkan(
        AfireMatrix4* out,
        float left,
        float right,
        float bottom,
        float top,
        float nearZ,
        float farZ);
AFIRE_SCRIPT_API void afire_mat4_mul(AfireMatrix4* out, const AfireMatrix4* a, const AfireMatrix4* b);
AFIRE_SCRIPT_API int afire_mat4_try_invert(AfireMatrix4* out, const AfireMatrix4* m);
AFIRE_SCRIPT_API void afire_mat4_camera2d_view_projection(
        AfireMatrix4* out,
        float orthoHalfHeight,
        float aspect,
        const AfireVector3* cameraPositionWorld);
AFIRE_SCRIPT_API void afire_camera2d_view_projection(
        const AfireCamera2D* camera,
        float framebufferWidth,
        float framebufferHeight,
        AfireMatrix4* out);
AFIRE_SCRIPT_API void afire_camera2d_billboard_basis(
        const AfireCamera2D* camera,
        AfireVector3* outRight,
        AfireVector3* outUp);

/* --- GameObject --- */
AFIRE_SCRIPT_API uint64_t afire_object_get_id(const AfireGameObject* object);
AFIRE_SCRIPT_API int afire_object_get_name(const AfireGameObject* object, char* outUtf8, uint32_t outCapacity);
AFIRE_SCRIPT_API void afire_object_set_name(AfireGameObject* object, const char* utf8Name);
/** Mirrors <c>Afire::GameObject::GetWorld</c>. */
AFIRE_SCRIPT_API AfireGameWorld* afire_object_get_world(AfireGameObject* object);
AFIRE_SCRIPT_API int afire_object_is_pending_destroy(const AfireGameObject* object);
AFIRE_SCRIPT_API int afire_object_get_tag(const AfireGameObject* object, char* outUtf8, uint32_t outCapacity);
AFIRE_SCRIPT_API void afire_object_set_tag(AfireGameObject* object, const char* utf8Tag);
AFIRE_SCRIPT_API int afire_object_is_active_self(const AfireGameObject* object);
AFIRE_SCRIPT_API void afire_object_set_active(AfireGameObject* object, int active);
AFIRE_SCRIPT_API int afire_object_is_active_in_hierarchy(const AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameObject* afire_object_get_parent(const AfireGameObject* object);
AFIRE_SCRIPT_API int afire_object_set_parent(AfireGameObject* object, AfireGameObject* newParent);
AFIRE_SCRIPT_API uint32_t afire_object_get_child_count(const AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameObject* afire_object_get_child(const AfireGameObject* object, uint32_t childIndex);
AFIRE_SCRIPT_API void afire_object_get_world_matrix(const AfireGameObject* object, AfireMatrix4* out);
/** Broadcasts to sibling components (mirrors <c>GameObject::EmitSignal</c>). @p payload may be null for an empty payload. */
AFIRE_SCRIPT_API void afire_object_emit_signal(
        AfireGameObject* object,
        AfireSignalId id,
        const AfireSignalPayload* payload,
        AfireGameComponent* sender);

typedef void (*AfireSignalScriptCallbackFn)(
        void* userData,
        AfireGameObject* owner,
        AfireSignalId id,
        const AfireSignalPayload* payload);

/** Adds <c>ScriptSignalListenerComponent</c> (sibling signal receiver for managed callbacks). */
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_script_signal_listener(AfireGameObject* object);
/** Returns existing listener on @p object or adds one. */
AFIRE_SCRIPT_API AfireGameComponent* afire_object_get_or_add_script_signal_listener(AfireGameObject* object);
AFIRE_SCRIPT_API void afire_script_signal_listener_set_listen_signal(
        AfireGameComponent* listener,
        AfireSignalId id);
AFIRE_SCRIPT_API AfireSignalId afire_script_signal_listener_get_listen_signal(
        const AfireGameComponent* listener);
AFIRE_SCRIPT_API void afire_script_signal_listener_set_callback(
        AfireGameComponent* listener,
        AfireSignalScriptCallbackFn callback,
        void* userData);

AFIRE_SCRIPT_API AfireGameObject* afire_world_find_game_object_with_tag(AfireGameWorld* world, const char* tag);
/** Like <c>FindGameObjectWithTag</c> with explicit inactive hierarchy inclusion. */
AFIRE_SCRIPT_API AfireGameObject* afire_world_find_game_object_with_tag_ex(
        AfireGameWorld* world,
        const char* tag,
        int includeInactive);
AFIRE_SCRIPT_API AfireGameObject* afire_world_find_game_object_by_name(
        AfireGameWorld* world,
        const char* utf8Name,
        int includeInactive);
/** Mirrors <c>GameWorld::SetParent</c> (child and optional parent must belong to @p world). */
AFIRE_SCRIPT_API int afire_world_set_parent(
        AfireGameWorld* world,
        AfireGameObject* child,
        AfireGameObject* newParent);
AFIRE_SCRIPT_API void afire_world_destroy_game_object_immediate(
        AfireGameWorld* world,
        AfireGameObject* object);
AFIRE_SCRIPT_API void afire_world_pump_assets(AfireGameWorld* world);
AFIRE_SCRIPT_API int afire_world_is_gltf_ready(AfireGameWorld* world, const char* path);
AFIRE_SCRIPT_API int afire_world_is_skinned_gltf_ready(AfireGameWorld* world, const char* path);
AFIRE_SCRIPT_API uint32_t afire_world_get_pending_asset_load_count(AfireGameWorld* world);
/** Writes up to @p capacity handles; returns total matches (may exceed @p capacity). */
AFIRE_SCRIPT_API uint32_t afire_world_query_collect_by_tag(
        AfireGameWorld* world,
        const char* tag,
        int includeInactive,
        AfireGameObject** outObjects,
        uint32_t capacity);
/** Batched collect via <c>Afire::WorldQuery</c> (null @p outObjects counts only). */
AFIRE_SCRIPT_API uint32_t afire_world_query_collect_filtered(
        AfireGameWorld* world,
        const AfireGameObjectQueryFilter* filter,
        AfireGameObject** outObjects,
        uint32_t capacity);

/* --- SceneManager (mirrors Afire::SceneManager on a GameWorld) --- */
AFIRE_SCRIPT_API AfireSceneManager* afire_scene_manager_create(AfireGameWorld* world);
AFIRE_SCRIPT_API void afire_scene_manager_destroy(AfireSceneManager* manager);
AFIRE_SCRIPT_API uint64_t afire_scene_manager_load_from_file(
        AfireSceneManager* manager,
        const char* path,
        const AfireSceneLoadOptions* options);
AFIRE_SCRIPT_API uint64_t afire_scene_manager_begin_load_async(
        AfireSceneManager* manager,
        const char* path,
        const AfireSceneLoadOptions* options);
AFIRE_SCRIPT_API void afire_scene_manager_pump(AfireSceneManager* manager);
AFIRE_SCRIPT_API int afire_scene_manager_is_scene_ready(
        AfireSceneManager* manager,
        uint64_t instanceId);
AFIRE_SCRIPT_API int afire_scene_manager_has_scene_failed(
        AfireSceneManager* manager,
        uint64_t instanceId);
AFIRE_SCRIPT_API void afire_scene_manager_unload_scene(AfireSceneManager* manager, uint64_t instanceId);
AFIRE_SCRIPT_API void afire_scene_manager_unload_all_scenes(AfireSceneManager* manager);
AFIRE_SCRIPT_API uint32_t afire_scene_manager_get_loaded_scene_count(AfireSceneManager* manager);
AFIRE_SCRIPT_API uint64_t afire_scene_manager_load_at_spawn_point(
        AfireSceneManager* manager,
        const char* scenePath,
        const char* spawnPointName,
        AfireSceneSpawnPose* outSpawnPose,
        const AfireSceneLoadOptions* options);
/** Fills @p outResult and up to @p outRootsCapacity root object handles. Returns 0 when @p manager or @p prefabPath is null. */
AFIRE_SCRIPT_API int afire_scene_manager_instantiate_prefab(
        AfireSceneManager* manager,
        const char* prefabPath,
        AfireGameObject* parent,
        const AfireVector3* position,
        const AfireQuaternion* rotation,
        const char* assetsRoot,
        int additive,
        int pumpUntilReady,
        AfirePrefabInstantiateResult* outResult,
        AfireGameObject** outRoots,
        uint32_t outRootsCapacity);

AFIRE_SCRIPT_API AfireGameComponent* afire_object_try_get_component_by_kind(
        AfireGameObject* object,
        AfireComponentKind kind);
AFIRE_SCRIPT_API AfireComponentKind afire_component_get_kind(const AfireGameComponent* component);
/** Adds a default-constructed component when supported for @p kind; otherwise returns null. */
AFIRE_SCRIPT_API AfireGameComponent* afire_object_get_or_add_default_component(
        AfireGameObject* object,
        AfireComponentKind kind);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_get_or_add_transform(AfireGameObject* object);

/* --- Add components (mirrors GameObject::AddComponent) --- */
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_mesh(
        AfireGameObject* object,
        AfireSceneMeshSlot slot,
        const AfireVector3* albedo);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_material_lit(
        AfireGameObject* object,
        const char* textureKeyOrPath,
        const AfireVector3* tint);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_material_emissive(
        AfireGameObject* object,
        const AfireVector3* emissiveRgb,
        float emissiveIntensity);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_sprite(
        AfireGameObject* object,
        const char* textureKeyOrPath,
        const AfireVector4* tint,
        const AfireVector4* uvRect,
        int sortOrder);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_sprite_animator(AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_sprite_2d_character_anim_fsm(AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_character_3d_anim_fsm(AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_tilemap(
        AfireGameObject* object,
        const char* atlasKeyOrPath,
        uint32_t mapWidth,
        uint32_t mapHeight,
        uint32_t atlasTilesU,
        uint32_t atlasTilesV,
        float tileWorldSize,
        int sortOrderBase);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_point_light(
        AfireGameObject* object,
        const AfireVector3* color,
        float intensity,
        float range);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_spot_light(
        AfireGameObject* object,
        const AfireVector3* color,
        float intensity,
        float range,
        float innerConeDegrees,
        float outerConeDegrees);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_sky(AfireGameObject* object, AfireSceneSkyMode mode);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_text_overlay(AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_ui_canvas(AfireGameObject* object, int sortOrder);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_particle_emitter(AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_vfx_player(AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_box_collider_2d(
        AfireGameObject* object,
        const AfireVector2* halfExtents,
        const AfireVector2* offset);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_circle_collider_2d(
        AfireGameObject* object,
        float radius,
        const AfireVector2* offset);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_rigidbody_2d(
        AfireGameObject* object,
        AfireRigidbodyBodyType2D bodyType,
        float gravityScale);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_box_collider_3d(
        AfireGameObject* object,
        const AfireVector3* halfExtents,
        const AfireVector3* offset);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_sphere_collider_3d(
        AfireGameObject* object,
        float radius,
        const AfireVector3* offset);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_rigidbody_3d(AfireGameObject* object);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_collision_sphere(
        AfireGameObject* object,
        float radius,
        const AfireVector3* localCenter);
AFIRE_SCRIPT_API int afire_object_add_skinned_character_from_gltf(
        AfireGameObject* object,
        AfireGameWorld* world,
        const char* gltfPath,
        AfireGameComponent** outSkinnedMesh,
        AfireGameComponent** outAnimator,
        AfireGameComponent** outMaterial);

/** Applies cached glTF material to the object's MaterialComponent (creates one if missing). */
AFIRE_SCRIPT_API int afire_object_apply_gltf_prop_material(
        AfireGameObject* object,
        AfireGameWorld* world,
        const char* gltfPath,
        const char* overrideBaseColorTextureKeyOrPath);

/**
 * Computes uniform scale for ~@p targetHeightMeters from skinned mesh bind-space bounds (ARPG Fox-style avatars).
 */
AFIRE_SCRIPT_API int afire_skinned_gltf_measure_avatar_layout(
        AfireGameWorld* world,
        const char* gltfPath,
        float targetHeightMeters,
        float* outUniformScale,
        AfireQuaternion* outBindFix,
        float* outFacingYawOffset,
        float* outFittedHeightMeters);

/* --- Transform --- */
AFIRE_SCRIPT_API void afire_transform_get_translation(
        const AfireGameComponent* transform,
        AfireVector3* out);
AFIRE_SCRIPT_API void afire_transform_set_translation(AfireGameComponent* transform, const AfireVector3* v);
AFIRE_SCRIPT_API void afire_transform_set_rotation(AfireGameComponent* transform, const AfireQuaternion* q);
AFIRE_SCRIPT_API void afire_transform_set_scale(AfireGameComponent* transform, const AfireVector3* s);
AFIRE_SCRIPT_API void afire_transform_set_uniform_scale(AfireGameComponent* transform, float s);

AFIRE_SCRIPT_API void afire_character_controller3_d_set_move_input(
        AfireGameComponent* component,
        const AfireVector3* worldVelocity);

/* --- Mesh --- */
AFIRE_SCRIPT_API void afire_mesh_get_albedo(const AfireGameComponent* mesh, AfireVector3* out);
AFIRE_SCRIPT_API void afire_mesh_set_albedo(AfireGameComponent* mesh, const AfireVector3* albedo);
AFIRE_SCRIPT_API int afire_mesh_set_mesh_by_key(
        AfireGameComponent* mesh,
        AfireGameWorld* world,
        const char* meshKeyOrPath);

/* --- Material --- */
AFIRE_SCRIPT_API void afire_material_set_tint(AfireGameComponent* material, const AfireVector3* tint);
AFIRE_SCRIPT_API void afire_material_set_metallic(AfireGameComponent* material, float metallic);
AFIRE_SCRIPT_API void afire_material_set_roughness(AfireGameComponent* material, float roughness);
AFIRE_SCRIPT_API void afire_material_set_emissive(
        AfireGameComponent* material,
        const AfireVector3* rgb,
        float intensity);
AFIRE_SCRIPT_API int afire_material_set_base_color_texture(
        AfireGameComponent* material,
        AfireGameWorld* world,
        const char* textureKeyOrPath);

/* --- Sprite --- */
AFIRE_SCRIPT_API void afire_sprite_set_tint(AfireGameComponent* sprite, const AfireVector4* tint);
AFIRE_SCRIPT_API void afire_sprite_set_uv_rect(AfireGameComponent* sprite, const AfireVector4* uvRect);
AFIRE_SCRIPT_API void afire_sprite_set_sort_order(AfireGameComponent* sprite, int sortOrder);

/* --- Render layers / sorting groups --- */
AFIRE_SCRIPT_API int afire_render_layer_register(const char* name, int sortingOrder);
AFIRE_SCRIPT_API int afire_render_layer_find(const char* name);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_render_layer(
        AfireGameObject* object,
        const char* layerName,
        int orderInLayer);
AFIRE_SCRIPT_API void afire_render_layer_set_order_in_layer(AfireGameComponent* layer, int orderInLayer);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_sorting_group(AfireGameObject* object, int sortingOrder);
AFIRE_SCRIPT_API void afire_sorting_group_set_enabled(AfireGameComponent* group, int enabled);
AFIRE_SCRIPT_API void afire_sorting_group_set_sorting_order(AfireGameComponent* group, int sortingOrder);
AFIRE_SCRIPT_API void afire_sorting_group_set_sort_at_root_world_y(AfireGameComponent* group, int enabled);

/* --- Camera2D / rigs --- */
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_camera_2d(
        AfireGameObject* object,
        float halfExtentY,
        int priority);
AFIRE_SCRIPT_API void afire_camera_2d_set_half_extent_y(AfireGameComponent* camera, float halfExtentY);
AFIRE_SCRIPT_API void afire_camera_2d_set_clip_planes(AfireGameComponent* camera, float nearZ, float farZ);
AFIRE_SCRIPT_API void afire_camera_2d_set_priority(AfireGameComponent* camera, int priority);
AFIRE_SCRIPT_API void afire_camera_2d_set_enabled(AfireGameComponent* camera, int enabled);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_camera_2d_rig(AfireGameObject* object);
AFIRE_SCRIPT_API void afire_camera_2d_rig_set_mode(AfireGameComponent* rig, int mode);
AFIRE_SCRIPT_API void afire_camera_2d_rig_set_target(AfireGameComponent* rig, AfireGameObject* target);
AFIRE_SCRIPT_API void afire_camera_2d_rig_set_target_offset(
        AfireGameComponent* rig,
        const AfireVector3* offset);
AFIRE_SCRIPT_API void afire_camera_2d_rig_set_follow_smooth_rate(AfireGameComponent* rig, float rate);
AFIRE_SCRIPT_API void afire_camera_2d_rig_set_look_ahead_scale(AfireGameComponent* rig, float scale);
AFIRE_SCRIPT_API void afire_camera_2d_rig_set_bounds(
        AfireGameComponent* rig,
        int useBounds,
        const AfireVector2* boundsMin,
        const AfireVector2* boundsMax);
AFIRE_SCRIPT_API void afire_camera_2d_rig_tick(
        AfireGameComponent* rig,
        AfireGameObject* owner,
        float deltaSeconds,
        float framebufferAspect);

/* --- Tilemap --- */
AFIRE_SCRIPT_API void afire_tilemap_set_tile(
        AfireGameComponent* tilemap,
        uint32_t x,
        uint32_t y,
        uint16_t tileId);

/* --- Lights --- */
AFIRE_SCRIPT_API void afire_point_light_set_color(AfireGameComponent* light, const AfireVector3* color);
AFIRE_SCRIPT_API void afire_point_light_set_intensity(AfireGameComponent* light, float intensity);
AFIRE_SCRIPT_API void afire_point_light_set_range(AfireGameComponent* light, float range);
AFIRE_SCRIPT_API void afire_point_light_set_enabled(AfireGameComponent* light, int enabled);
AFIRE_SCRIPT_API void afire_spot_light_set_color(AfireGameComponent* light, const AfireVector3* color);
AFIRE_SCRIPT_API void afire_spot_light_set_intensity(AfireGameComponent* light, float intensity);
AFIRE_SCRIPT_API void afire_spot_light_set_range(AfireGameComponent* light, float range);
AFIRE_SCRIPT_API void afire_spot_light_set_cones(
        AfireGameComponent* light,
        float innerConeDegrees,
        float outerConeDegrees);
AFIRE_SCRIPT_API void afire_spot_light_set_enabled(AfireGameComponent* light, int enabled);

/* --- Sky --- */
AFIRE_SCRIPT_API void afire_sky_set_mode(AfireGameComponent* sky, AfireSceneSkyMode mode);
AFIRE_SCRIPT_API void afire_sky_set_tint(AfireGameComponent* sky, const AfireVector3* tint);
AFIRE_SCRIPT_API void afire_sky_set_enabled(AfireGameComponent* sky, int enabled);

/* --- Text overlay --- */
AFIRE_SCRIPT_API void afire_text_overlay_set_text(AfireGameComponent* text, const char* utf8);
AFIRE_SCRIPT_API void afire_text_overlay_set_screen_position(AfireGameComponent* text, float x, float y);
AFIRE_SCRIPT_API void afire_text_overlay_set_font_size_pixels(AfireGameComponent* text, float px);
AFIRE_SCRIPT_API void afire_text_overlay_set_color(AfireGameComponent* text, const AfireVector3* rgb);
AFIRE_SCRIPT_API void afire_text_overlay_set_alpha(AfireGameComponent* text, float alpha);
AFIRE_SCRIPT_API void afire_text_overlay_set_visible(AfireGameComponent* text, int visible);

/* --- UI canvas --- */
AFIRE_SCRIPT_API void afire_ui_canvas_set_enabled(AfireGameComponent* canvas, int enabled);
AFIRE_SCRIPT_API void afire_ui_canvas_set_sort_order(AfireGameComponent* canvas, int sortOrder);
AFIRE_SCRIPT_API void afire_ui_canvas_clear_root(AfireGameComponent* canvas);

/* --- Rigidbody 2D / 3D --- */
AFIRE_SCRIPT_API void afire_rigidbody_2d_get_velocity(const AfireGameComponent* body, AfireVector2* out);
AFIRE_SCRIPT_API void afire_rigidbody_2d_set_velocity(AfireGameComponent* body, const AfireVector2* v);
AFIRE_SCRIPT_API int afire_rigidbody_2d_is_grounded(const AfireGameComponent* body);
AFIRE_SCRIPT_API void afire_rigidbody_3d_get_velocity(const AfireGameComponent* body, AfireVector3* out);
AFIRE_SCRIPT_API void afire_rigidbody_3d_set_velocity(AfireGameComponent* body, const AfireVector3* v);
AFIRE_SCRIPT_API void afire_rigidbody_3d_get_angular_velocity(const AfireGameComponent* body, AfireVector3* out);
AFIRE_SCRIPT_API void afire_rigidbody_3d_set_angular_velocity(AfireGameComponent* body, const AfireVector3* v);
AFIRE_SCRIPT_API void afire_rigidbody_3d_set_linear_damping(AfireGameComponent* body, float v);
AFIRE_SCRIPT_API void afire_rigidbody_3d_set_angular_damping(AfireGameComponent* body, float v);
AFIRE_SCRIPT_API void afire_rigidbody_3d_set_restitution(AfireGameComponent* body, float v);
AFIRE_SCRIPT_API void afire_rigidbody_3d_set_inverse_mass(AfireGameComponent* body, float inverseMass);

/* --- Collision filter helpers (mirrors CollisionFilter2D) --- */
AFIRE_SCRIPT_API uint16_t afire_collision_filter_2d_layer_bit(uint32_t layerIndex);
AFIRE_SCRIPT_API uint16_t afire_collision_filter_2d_all_layers_mask(void);
AFIRE_SCRIPT_API uint16_t afire_collision_filter_2d_default_category(void);

/* --- 2D physics queries (mirrors PhysicsQueries2D.hpp) --- */
AFIRE_SCRIPT_API uint32_t afire_physics_query_overlap_circle_world_2d(
        AfireGameWorld* world,
        float centerX,
        float centerY,
        float radius,
        const AfirePhysicsQueryFilter2D* filter,
        AfirePhysicsQueryHit2D* outHits,
        uint32_t maxHits,
        float cellWorldSize);
AFIRE_SCRIPT_API uint32_t afire_physics_query_overlap_arc_world_statics_2d(
        AfireGameWorld* world,
        float originX,
        float originY,
        float radius,
        float dirX,
        float dirY,
        float halfAngleRadians,
        const AfirePhysicsQueryFilter2D* filter,
        AfirePhysicsQueryHit2D* outHits,
        uint32_t maxHits,
        float cellWorldSize);

/* --- Box collider 2D --- */
AFIRE_SCRIPT_API void afire_box_collider_2d_set_is_trigger(AfireGameComponent* collider, int isTrigger);
AFIRE_SCRIPT_API void afire_box_collider_2d_set_half_extents(AfireGameComponent* collider, const AfireVector2* halfExtents);
AFIRE_SCRIPT_API void afire_box_collider_2d_set_category_bits(AfireGameComponent* collider, uint16_t bits);
AFIRE_SCRIPT_API void afire_box_collider_2d_set_mask_bits(AfireGameComponent* collider, uint16_t bits);

/* --- Circle collider 2D --- */
AFIRE_SCRIPT_API void afire_circle_collider_2d_set_is_trigger(AfireGameComponent* collider, int isTrigger);
AFIRE_SCRIPT_API void afire_circle_collider_2d_set_radius(AfireGameComponent* collider, float radius);
AFIRE_SCRIPT_API void afire_circle_collider_2d_set_category_bits(AfireGameComponent* collider, uint16_t bits);
AFIRE_SCRIPT_API void afire_circle_collider_2d_set_mask_bits(AfireGameComponent* collider, uint16_t bits);

/* --- Animator (mirrors AnimatorComponent) --- */
AFIRE_SCRIPT_API uint32_t afire_animator_get_clip_index(const AfireGameComponent* animator);
AFIRE_SCRIPT_API float afire_animator_get_time_seconds(const AfireGameComponent* animator);
AFIRE_SCRIPT_API float afire_animator_get_speed(const AfireGameComponent* animator);
AFIRE_SCRIPT_API void afire_animator_set_clip_index(AfireGameComponent* animator, uint32_t clipIndex);
AFIRE_SCRIPT_API void afire_animator_set_speed(AfireGameComponent* animator, float speed);
AFIRE_SCRIPT_API void afire_animator_set_time_seconds(AfireGameComponent* animator, float timeSeconds);
AFIRE_SCRIPT_API uint32_t afire_animator_get_clip_count(const AfireGameComponent* animator);
AFIRE_SCRIPT_API uint32_t afire_animator_get_loop_mode(const AfireGameComponent* animator);
AFIRE_SCRIPT_API void afire_animator_set_loop_mode(AfireGameComponent* animator, uint32_t loopMode);
AFIRE_SCRIPT_API int afire_animator_is_clip_finished(const AfireGameComponent* animator);
AFIRE_SCRIPT_API void afire_animator_set_clip_index_with_crossfade(
        AfireGameComponent* animator,
        uint32_t clipIndex,
        float crossfadeDurationSec);
AFIRE_SCRIPT_API void afire_animator_set_locomotion_blend(
        AfireGameComponent* animator,
        uint32_t clipA,
        uint32_t clipB,
        float blend01);
AFIRE_SCRIPT_API void afire_animator_clear_locomotion_blend(AfireGameComponent* animator);
AFIRE_SCRIPT_API int afire_animator_is_locomotion_blending(const AfireGameComponent* animator);
AFIRE_SCRIPT_API float afire_animator_get_locomotion_blend01(const AfireGameComponent* animator);
AFIRE_SCRIPT_API uint32_t afire_animator_get_locomotion_blend_clip_a(const AfireGameComponent* animator);
AFIRE_SCRIPT_API uint32_t afire_animator_get_locomotion_blend_clip_b(const AfireGameComponent* animator);
AFIRE_SCRIPT_API int afire_animator_is_crossfading(const AfireGameComponent* animator);
AFIRE_SCRIPT_API float afire_animator_get_crossfade_blend01(const AfireGameComponent* animator);
AFIRE_SCRIPT_API int32_t afire_animator_find_clip_index_by_name(const AfireGameComponent* animator, const char* name);
AFIRE_SCRIPT_API int afire_animator_get_clip_name(
        const AfireGameComponent* animator,
        uint32_t clipIndex,
        char* outUtf8,
        uint32_t outCapacity);

/* --- Sprite animator (2D flipbook) --- */
AFIRE_SCRIPT_API void afire_sprite_animator_set_uniform_grid(
        AfireGameComponent* animator,
        uint32_t columns,
        uint32_t rows);
AFIRE_SCRIPT_API void afire_sprite_animator_clear_clips(AfireGameComponent* animator);
AFIRE_SCRIPT_API void afire_sprite_animator_add_clip(
        AfireGameComponent* animator,
        const AfireSpriteAnimationClip* clip);
AFIRE_SCRIPT_API void afire_sprite_animator_set_clip_index(AfireGameComponent* animator, uint32_t clipIndex);
AFIRE_SCRIPT_API uint32_t afire_sprite_animator_get_clip_index(const AfireGameComponent* animator);
AFIRE_SCRIPT_API uint32_t afire_sprite_animator_get_clip_count(const AfireGameComponent* animator);
AFIRE_SCRIPT_API int afire_sprite_animator_is_current_clip_finished(const AfireGameComponent* animator);
AFIRE_SCRIPT_API void afire_sprite_animator_compute_uniform_grid_uv(
        uint32_t columns,
        uint32_t rows,
        uint32_t linearFrame,
        AfireVector4* outUvRect);

/* --- Sprite2D character animation FSM --- */
AFIRE_SCRIPT_API void afire_sprite_2d_fsm_set_locomotion_clips(
        AfireGameComponent* fsm,
        uint32_t idleClipIndex,
        uint32_t moveClipIndex);
AFIRE_SCRIPT_API void afire_sprite_2d_fsm_set_combat_clips(
        AfireGameComponent* fsm,
        uint32_t attackClipIndex,
        uint32_t hurtClipIndex);
AFIRE_SCRIPT_API void afire_sprite_2d_fsm_set_move_speed_threshold(AfireGameComponent* fsm, float worldUnits);
AFIRE_SCRIPT_API void afire_sprite_2d_fsm_set_locomotion_source(
        AfireGameComponent* fsm,
        AfireSprite2DAnimLocomotionSource source);
AFIRE_SCRIPT_API void afire_sprite_2d_fsm_request_hurt(AfireGameComponent* fsm);
AFIRE_SCRIPT_API void afire_sprite_2d_fsm_request_attack(AfireGameComponent* fsm);

/* --- 3D character animation FSM --- */
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_locomotion_clips(
        AfireGameComponent* fsm,
        uint32_t idleClipIndex,
        uint32_t walkClipIndex,
        uint32_t runClipIndex);
AFIRE_SCRIPT_API void afire_char_3d_fsm_configure_locomotion_from_skeleton(
        AfireGameComponent* fsm,
        const AfireGameComponent* animator,
        uint32_t walkClipFallback);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_attack_clip(AfireGameComponent* fsm, uint32_t attackClipIndex);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_combat_clips(
        AfireGameComponent* fsm,
        uint32_t attackClipIndex,
        uint32_t hurtClipIndex,
        uint32_t staggerClipIndex,
        uint32_t deathClipIndex);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_hurt_clip(AfireGameComponent* fsm, uint32_t hurtClipIndex);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_stagger_clip(AfireGameComponent* fsm, uint32_t staggerClipIndex);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_death_clip(AfireGameComponent* fsm, uint32_t deathClipIndex);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_walk_speed_threshold(AfireGameComponent* fsm, float metersPerSecond);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_run_speed_threshold(AfireGameComponent* fsm, float metersPerSecond);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_crossfade_duration(AfireGameComponent* fsm, float seconds);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_locomotion_driving_enabled(AfireGameComponent* fsm, int enabled);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_locomotion_input(AfireGameComponent* fsm, int moving, int sprint);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_manual_clip(
        AfireGameComponent* fsm,
        uint32_t clipIndex,
        uint32_t loopMode);
AFIRE_SCRIPT_API void afire_char_3d_fsm_clear_manual_clip(AfireGameComponent* fsm);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_locomotion_blend_enabled(AfireGameComponent* fsm, int enabled);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_combat_blackboard_int_slot(AfireGameComponent* fsm, size_t slotOrMax);
AFIRE_SCRIPT_API void afire_char_3d_fsm_request_hurt(AfireGameComponent* fsm);
AFIRE_SCRIPT_API void afire_char_3d_fsm_request_attack(AfireGameComponent* fsm);
AFIRE_SCRIPT_API void afire_char_3d_fsm_request_stagger(AfireGameComponent* fsm);
AFIRE_SCRIPT_API void afire_char_3d_fsm_request_death(AfireGameComponent* fsm);
AFIRE_SCRIPT_API int afire_char_3d_fsm_is_dead(const AfireGameComponent* fsm);
AFIRE_SCRIPT_API void afire_char_3d_fsm_set_locomotion_analog_speed(AfireGameComponent* fsm, float speedMetersPerSecond);

/* --- Animation events (3D) --- */
typedef struct AfireAnimationEventPayload {
    const char* eventName;
    uint32_t clipIndex;
    float timeSeconds;
} AfireAnimationEventPayload;

typedef void (*AfireAnimationEventCallbackFn)(
        void* userData,
        AfireGameObject* owner,
        const AfireAnimationEventPayload* payload);

AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_animation_event_receiver(AfireGameObject* object);
AFIRE_SCRIPT_API void afire_anim_event_receiver_clear_markers(AfireGameComponent* receiver);
AFIRE_SCRIPT_API void afire_anim_event_receiver_import_from_skeleton(
        AfireGameComponent* receiver,
        const AfireGameComponent* animator);
AFIRE_SCRIPT_API void afire_anim_event_receiver_set_callback(
        AfireGameComponent* receiver,
        AfireAnimationEventCallbackFn callback,
        void* userData);

/* --- Attachment socket (3D) --- */
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_attachment_socket(AfireGameObject* object);
AFIRE_SCRIPT_API void afire_attachment_socket_set_source_object(
        AfireGameComponent* socket,
        AfireGameObject* sourceObject);
AFIRE_SCRIPT_API void afire_attachment_socket_set_attached_object(
        AfireGameComponent* socket,
        AfireGameObject* attachedObject);
AFIRE_SCRIPT_API void afire_attachment_socket_set_joint_index(AfireGameComponent* socket, uint32_t jointIndex);
AFIRE_SCRIPT_API int afire_attachment_socket_set_joint_by_name_pattern(
        AfireGameComponent* socket,
        const char* substring);
AFIRE_SCRIPT_API void afire_attachment_socket_set_local_offset(
        AfireGameComponent* socket,
        const AfireVector3* offset);
AFIRE_SCRIPT_API void afire_attachment_socket_set_enabled(AfireGameComponent* socket, int enabled);

/* --- Particle emitter (subset) --- */
AFIRE_SCRIPT_API void afire_particle_emitter_set_enabled(AfireGameComponent* emitter, int enabled);
AFIRE_SCRIPT_API void afire_particle_emitter_set_rate(AfireGameComponent* emitter, float particlesPerSecond);
AFIRE_SCRIPT_API void afire_particle_emitter_set_max_particles(AfireGameComponent* emitter, int maxParticles);

AFIRE_SCRIPT_API void afire_vfx_play(
        AfireGameWorld* world,
        const char* assetKeyOrBuiltin,
        float worldX,
        float worldY,
        float worldZ);
AFIRE_SCRIPT_API void afire_vfx_player_set_asset_key(AfireGameComponent* player, const char* assetKey);
AFIRE_SCRIPT_API void afire_vfx_player_play(AfireGameObject* object, AfireGameComponent* player);
AFIRE_SCRIPT_API void afire_vfx_player_play_once(AfireGameObject* object, AfireGameComponent* player);
AFIRE_SCRIPT_API void afire_vfx_player_stop(AfireGameObject* object, AfireGameComponent* player);

/* --- Wind / foliage (F0–F2) --- */
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_wind_environment(AfireGameObject* object);

AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_foliage_instanced_mesh(AfireGameObject* object);
AFIRE_SCRIPT_API void afire_foliage_instanced_set_enabled(AfireGameComponent* foliage, int enabled);
AFIRE_SCRIPT_API int afire_foliage_instanced_get_enabled(const AfireGameComponent* foliage);
AFIRE_SCRIPT_API int afire_foliage_instanced_set_blade_mesh_key(
        AfireGameComponent* foliage,
        AfireGameWorld* world,
        const char* meshKeyOrPath);
AFIRE_SCRIPT_API int afire_foliage_instanced_set_albedo_texture_key(
        AfireGameComponent* foliage,
        AfireGameWorld* world,
        const char* textureKeyOrPath);
AFIRE_SCRIPT_API void afire_foliage_instanced_get_albedo_tint(const AfireGameComponent* foliage, AfireVector3* outRgb);
AFIRE_SCRIPT_API void afire_foliage_instanced_set_albedo_tint(AfireGameComponent* foliage, const AfireVector3* rgb);
AFIRE_SCRIPT_API float afire_foliage_instanced_get_alpha_cutoff(const AfireGameComponent* foliage);
AFIRE_SCRIPT_API void afire_foliage_instanced_set_alpha_cutoff(AfireGameComponent* foliage, float value);
AFIRE_SCRIPT_API float afire_foliage_instanced_get_wind_bend_scale(const AfireGameComponent* foliage);
AFIRE_SCRIPT_API void afire_foliage_instanced_set_wind_bend_scale(AfireGameComponent* foliage, float scale);
AFIRE_SCRIPT_API void afire_foliage_instanced_configure_grid(
        AfireGameComponent* foliage,
        int columns,
        int rows,
        float spacingMeters);
AFIRE_SCRIPT_API void afire_foliage_instanced_configure_grid_within_square(
        AfireGameComponent* foliage,
        float halfExtentMeters,
        float spacingMeters,
        float edgeMarginMeters);

AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_terrain(
        AfireGameObject* object,
        int subdivX,
        int subdivZ,
        float halfExtentX,
        float halfExtentZ,
        float heightScale,
        const AfireVector3* meshAlbedoRgb);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_directional_light(
        AfireGameObject* object,
        const AfireVector3* colorRgb,
        float intensity);
AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_sound_cue(AfireGameObject* object);

AFIRE_SCRIPT_API AfireGameComponent* afire_object_add_grass_field(AfireGameObject* object);
AFIRE_SCRIPT_API int afire_grass_field_set_blade_mesh_key(
        AfireGameComponent* grass,
        AfireGameWorld* world,
        const char* meshKeyOrPath);
AFIRE_SCRIPT_API int afire_grass_field_set_albedo_texture_key(
        AfireGameComponent* grass,
        AfireGameWorld* world,
        const char* textureKeyOrPath);

/* --- Platformer combat helpers (manual; not catalog-driven) --- */
AFIRE_SCRIPT_API void afire_projectile2_d_activate(
        AfireGameComponent* projectile,
        const AfireVector2* worldPosition,
        const AfireVector2* velocity,
        AfireGameObject* instigator);
AFIRE_SCRIPT_API void afire_projectile2_d_set_target_filter(
        AfireGameComponent* projectile,
        const AfirePhysicsQueryFilter2D* filter);
AFIRE_SCRIPT_API void afire_animation_hitbox2_d_set_query_filter(
        AfireGameComponent* hitbox,
        const AfirePhysicsQueryFilter2D* filter);
AFIRE_SCRIPT_API void afire_damage_zone2_d_set_target_filter(
        AfireGameComponent* zone,
        const AfirePhysicsQueryFilter2D* filter);

#include "afire/scripting/AfireInteropComponentBindings.generated.h"

#ifdef __cplusplus
}
#endif

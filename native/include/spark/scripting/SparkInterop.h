#pragma once

/**
 * Stable C ABI between native Spark and managed (CoreCLR) code.
 * ClangSharp parses this header to emit one-to-one C# types.
 * Regenerate bindings after changes: tools/generate-csharp-bindings.sh
 */

#include "spark/scripting/SparkInteropTypes.h"

#include <stddef.h>
#include <stdint.h>

/* ClangSharp does not model GCC visibility attributes — strip export macros when generating C#. */
#if defined(SPARK_BINDINGS_GENERATION)
#define SPARK_SCRIPT_API
#elif defined(_WIN32)
#if defined(SPARK_INTEROP_EXPORTS)
#define SPARK_SCRIPT_API __declspec(dllexport)
#else
#define SPARK_SCRIPT_API __declspec(dllimport)
#endif
#else
#define SPARK_SCRIPT_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* --- Opaque handles --- */
typedef struct SparkEngineContext SparkEngineContext;
typedef struct SparkScene SparkScene;
typedef struct SparkGameWorld SparkGameWorld;
typedef struct SparkGameObject SparkGameObject;
typedef struct SparkGameComponent SparkGameComponent;
typedef struct SparkSceneManager SparkSceneManager;
typedef struct SparkInput SparkInput;
typedef struct SparkRenderFrame SparkRenderFrame;

typedef struct SparkFrameTiming {
    float deltaTimeSeconds;
    float totalTimeSeconds;
    uint64_t frameIndex;
} SparkFrameTiming;

#include "spark/scripting/SparkInteropComponentKinds.h"

typedef void (*SparkGameOnAttachFn)(void* userData, SparkEngineContext* context);
typedef void (*SparkGameOnDetachFn)(void* userData);
typedef void (*SparkGameOnUpdateFn)(void* userData, const SparkFrameTiming* timing, SparkEngineContext* context);
typedef void (*SparkGameOnRenderFn)(void* userData, SparkRenderFrame* frame, SparkEngineContext* context);

typedef struct SparkManagedGameCallbacks {
    void* userData;
    SparkGameOnAttachFn onAttach;
    SparkGameOnDetachFn onDetach;
    SparkGameOnUpdateFn onUpdate;
    SparkGameOnRenderFn onRender;
} SparkManagedGameCallbacks;

typedef struct SparkHostApi {
    uint32_t structSize;
    int (*registerManagedGame)(const SparkManagedGameCallbacks* callbacks);
} SparkHostApi;

typedef int (*SparkScriptEntryInitializeFn)(const SparkHostApi* hostApi);

SPARK_SCRIPT_API int spark_script_host_run(int argc, const char* const* argv);

/* --- Engine / context / input --- */
SPARK_SCRIPT_API void spark_context_get_framebuffer_size(
        const SparkEngineContext* context,
        int* outWidth,
        int* outHeight);
SPARK_SCRIPT_API SparkInput* spark_context_get_input(SparkEngineContext* context);
SPARK_SCRIPT_API SparkScene* spark_context_try_get_scene(SparkEngineContext* context);
SPARK_SCRIPT_API void spark_context_set_scene_render_params(
        SparkEngineContext* context,
        const void* params,
        uint32_t paramsByteSize);
SPARK_SCRIPT_API void spark_context_process_ui_input(SparkEngineContext* context);
/** Requests application exit (same as GLFW close on the engine window). */
SPARK_SCRIPT_API void spark_context_request_window_close(SparkEngineContext* context);

/**
 * Loads a bundled/relative audio asset and sets looping (or one-shot) background music.
 * @return 1 on success, 0 if context/engine/path failed.
 */
SPARK_SCRIPT_API int spark_context_try_set_background_music(
        SparkEngineContext* context,
        const char* assetPathUtf8,
        float volume,
        int loop);
SPARK_SCRIPT_API void spark_context_clear_background_music(SparkEngineContext* context);

SPARK_SCRIPT_API int spark_input_is_key_down(const SparkInput* input, int keyCode);
SPARK_SCRIPT_API int spark_input_is_key_pressed_this_frame(const SparkInput* input, int keyCode);
SPARK_SCRIPT_API float spark_input_get_mouse_delta_x(const SparkInput* input);
SPARK_SCRIPT_API float spark_input_get_mouse_delta_y(const SparkInput* input);
SPARK_SCRIPT_API int spark_input_is_mouse_button_down(const SparkInput* input, int button);
SPARK_SCRIPT_API int spark_input_is_mouse_button_pressed_this_frame(const SparkInput* input, int button);
SPARK_SCRIPT_API int spark_input_is_mouse_button_released_this_frame(const SparkInput* input, int button);
SPARK_SCRIPT_API float spark_input_get_scroll_delta_y(const SparkInput* input);
SPARK_SCRIPT_API void spark_input_get_cursor_framebuffer_pixels(
        const SparkInput* input,
        float* outX,
        float* outY,
        int drawableWidth,
        int drawableHeight);
SPARK_SCRIPT_API void spark_input_set_cursor_captured(SparkInput* input, int capture);
SPARK_SCRIPT_API int spark_input_is_cursor_captured(const SparkInput* input);

/* --- Scene / world lifecycle --- */
SPARK_SCRIPT_API SparkGameWorld* spark_scene_get_world(SparkScene* scene);
SPARK_SCRIPT_API void spark_world_update_game_objects(
        SparkGameWorld* world,
        const SparkFrameTiming* timing,
        SparkEngineContext* context);
SPARK_SCRIPT_API void spark_world_process_sound_cues(SparkGameWorld* world, SparkEngineContext* context);
SPARK_SCRIPT_API void spark_world_process_vfx(SparkGameWorld* world);
SPARK_SCRIPT_API void spark_world_simulate_game_ai(
        SparkGameWorld* world,
        const SparkFrameTiming* timing,
        SparkEngineContext* context);
SPARK_SCRIPT_API void spark_world_physics_simulate_2d(
        SparkGameWorld* world,
        const SparkFrameTiming* timing,
        const SparkPhysicsWorld2DSettings* settings);
SPARK_SCRIPT_API void spark_world_physics_simulate_3d(SparkGameWorld* world, const SparkFrameTiming* timing);
SPARK_SCRIPT_API void spark_world_simulate_character_controllers_3d(
        SparkGameWorld* world,
        const SparkFrameTiming* timing,
        const SparkCharacterController3DSettings* settings);

/** Post-physics gameplay flush (pickup deferred destroys). Call after <c>spark_world_physics_simulate_2d</c>. */
SPARK_SCRIPT_API void spark_world_run_gameplay_slice(SparkGameWorld* world);
/** Same as <c>spark_world_run_gameplay_slice</c> (WorldGameplay::AfterPhysics2D). */
SPARK_SCRIPT_API void spark_world_gameplay_after_physics_2d(SparkGameWorld* world);
/** Interact press for 2D/3D interactables (WorldGameplay::InteractPress). */
SPARK_SCRIPT_API int spark_world_gameplay_interact_press(SparkGameWorld* world, SparkGameObject* instigator);
/** If @p pressed is non-zero, runs interact press (WorldGameplay::InteractIfPressed2D). */
SPARK_SCRIPT_API void spark_world_gameplay_interact_if_pressed_2d(
        SparkGameWorld* world,
        SparkGameObject* instigator,
        int pressed);
/** Grid-nav pump (NavSubsystem::ProcessGridNav2D). Place before movement when not using full RunAi. */
SPARK_SCRIPT_API void spark_world_process_grid_nav_2d(SparkGameWorld* world, float deltaTimeSeconds);

SPARK_SCRIPT_API SparkGameObject* spark_world_create_game_object(SparkGameWorld* world, const char* utf8Name);
SPARK_SCRIPT_API void spark_world_destroy_game_object(SparkGameWorld* world, SparkGameObject* object);
SPARK_SCRIPT_API void spark_world_destroy_game_object_at_end_of_frame(
        SparkGameWorld* world,
        SparkGameObject* object);
SPARK_SCRIPT_API SparkGameObject* spark_world_try_get_game_object_by_id(SparkGameWorld* world, uint64_t entityId);
SPARK_SCRIPT_API int spark_world_is_game_object_alive(SparkGameWorld* world, SparkGameObject* object);
SPARK_SCRIPT_API int spark_world_load_gltf(SparkGameWorld* world, const char* path);
SPARK_SCRIPT_API int spark_world_load_skinned_gltf(SparkGameWorld* world, const char* path);
SPARK_SCRIPT_API int spark_world_load_texture(SparkGameWorld* world, const char* path);
/** Registers a sky-sphere mesh (radius 1) under @p cacheKey for use with MeshComponent::SetMeshByKey. */
SPARK_SCRIPT_API int spark_world_register_sky_sphere_mesh(
        SparkGameWorld* world,
        const char* cacheKey,
        float radius,
        int latitudeSegments,
        int longitudeSegments);
/** Loads a texture file and registers it under @p cacheKey (also resolvable by @p filePath). */
SPARK_SCRIPT_API int spark_world_register_texture_from_file(
        SparkGameWorld* world,
        const char* filePath,
        const char* cacheKey);
SPARK_SCRIPT_API int spark_world_register_checkerboard_texture(
        SparkGameWorld* world,
        const char* cacheKey,
        uint32_t size,
        uint32_t tilePixels,
        const SparkVector3* colorA,
        const SparkVector3* colorB);

/** Registers an RGBA8 CPU texture under @p cacheKey (nearest-filtered for pixel art). */
SPARK_SCRIPT_API int spark_world_register_rgba8_texture(
        SparkGameWorld* world,
        const char* cacheKey,
        uint32_t width,
        uint32_t height,
        const uint8_t* rgba,
        uint32_t byteCount,
        int nearestFilter);

/** Tetris block atlas (4×2 cells) under @p cacheKey — matches C++ <c>MakeTetrisBlockAtlas</c>. */
SPARK_SCRIPT_API int spark_world_register_tetris2d_block_atlas(
        SparkGameWorld* world,
        const char* cacheKey);

/** Connect-3 gem atlas (3×2 cells) under @p cacheKey — matches C++ <c>MakeGemAtlas</c>. */
SPARK_SCRIPT_API int spark_world_register_connect3_gem_atlas(
        SparkGameWorld* world,
        const char* cacheKey);

/**
 * Space Invaders ships/projectiles/fx textures (Kenney SpaceShooter when present).
 * Keys: <c>spark/spaceinv/ships</c>, <c>spark/spaceinv/projectiles</c>, <c>spark/spaceinv/fx</c>.
 */
SPARK_SCRIPT_API int spark_world_register_space_invaders2d_art(
        SparkGameWorld* world,
        SparkSpaceInvaders2DArtInfo* outInfo);

/** Registers Kenney platformer tilesheet + player atlas (procedural fallbacks when PNGs are missing). */
SPARK_SCRIPT_API int spark_world_register_platformer2d_demo_textures(
        SparkGameWorld* world,
        SparkPlatformer2DAssetsInfo* outInfo);

/** Mirrors <c>ThreeDDemo::Load</c> dirt + brick texture registration (<c>spark/demo/checker</c>, brick key out). */
SPARK_SCRIPT_API int spark_world_register_three_d_demo_textures(
        SparkGameWorld* world,
        char* outBrickTextureKey,
        int brickKeyCap);

/** Mirrors <c>SkyDemo::Load</c> soil ground mesh + diffuse (<c>spark/demo/ground</c> + soil/baked key). */
SPARK_SCRIPT_API int spark_world_register_sky_demo_ground(
        SparkGameWorld* world,
        char* outTextureKey,
        int textureKeyCap,
        float* outRoughness);

/** Mirrors <c>SkyDemo</c> HDR probe order (build default HDR, then asset fallbacks). */
SPARK_SCRIPT_API int spark_demo_try_register_sky_hdr(SparkGameWorld* world, char* outLabel, int labelCap);

/** Bounds-based uniform scale like <c>ThreeDDemo::SpawnHero</c> / <c>SpawnChair</c>. */
SPARK_SCRIPT_API int spark_gltf_try_measure_rigid_layout(
        SparkGameWorld* world,
        const char* gltfPath,
        float targetMaxExtent,
        float defaultUniformScale,
        float* outUniformScale,
        float* outBoundsMinY);

/** Full glTF PBR bind (<c>GltfAssetBinder::BindRigidMesh</c>). */
SPARK_SCRIPT_API int spark_object_bind_rigid_gltf_mesh(
        SparkGameObject* object,
        SparkGameWorld* world,
        const char* gltfPath);

/** Full glTF PBR bind for skinned meshes (<c>GltfAssetBinder::BindSkinnedMesh</c>). */
SPARK_SCRIPT_API int spark_object_bind_skinned_gltf_mesh(
        SparkGameObject* object,
        SparkGameWorld* world,
        const char* gltfPath);

/** Terrain demo — soil texture key <c>spark/terrain/ground</c>. */
SPARK_SCRIPT_API int spark_world_register_terrain_demo_ground(SparkGameWorld* world);

SPARK_SCRIPT_API SparkGameComponent* spark_object_add_terrain_with_settings(
        SparkGameObject* object,
        const SparkTerrainGeneratorSettings* settings,
        const SparkVector3* meshAlbedoRgb);

SPARK_SCRIPT_API void spark_terrain_reset_heights_to_procedural(
        SparkGameComponent* terrain,
        SparkGameObject* owner);

/** Island shoreline falloff (WaterLake / outdoor demos). */
SPARK_SCRIPT_API void spark_terrain_apply_island_falloff(
        SparkGameComponent* terrain,
        SparkGameObject* owner,
        float innerRadius,
        float outerRadius,
        float seabedY);

SPARK_SCRIPT_API int spark_terrain_try_sample_height_world(
        SparkGameComponent* terrain,
        SparkGameObject* owner,
        float worldX,
        float worldZ,
        float* outHeightY);

SPARK_SCRIPT_API int spark_terrain_try_raycast_world(
        SparkGameComponent* terrain,
        SparkGameObject* owner,
        const SparkVector3* rayOriginWorld,
        const SparkVector3* rayDirWorld,
        float maxDistance,
        SparkVector3* outHitWorld);

SPARK_SCRIPT_API int spark_demo_terrain_screen_to_world_ray(
        int fbW,
        int fbH,
        float px,
        float py,
        const SparkMatrix4* invViewProj,
        SparkVector3* outOrigin,
        SparkVector3* outDir);

SPARK_SCRIPT_API void spark_scene_submit_terrain_demo_from_world(
        SparkGameWorld* world,
        SparkEngineContext* context,
        const SparkMatrix4* viewProjection,
        const SparkVector3* cameraPositionWorld,
        const SparkVector3* lightDirectionWorld,
        const SparkVector3* lightColor,
        float lightIntensity,
        const SparkVector3* ambientColor,
        int enableParticles,
        const SparkVector3* particleCameraRight,
        const SparkVector3* particleCameraUp,
        float sceneTimeSeconds,
        SparkSpriteSortMode spriteSortMode,
        int ssaoEnabled);
/** Loads Roboto UI fonts from build tree / assets/fonts (required for TextOverlay HUD). */
SPARK_SCRIPT_API int spark_world_mount_platformer_ui_font(SparkGameWorld* world);
/** UV rect for Kenney simplified platformer tilesheet tile number (1-based pack index). */
SPARK_SCRIPT_API void spark_platformer2d_kenney_tile_uv(uint32_t tileOneBased, SparkVector4* outUvRect);

/* --- Scene submit (mirrors SceneSubmit.hpp) --- */
SPARK_SCRIPT_API void spark_scene_fill_standard_lit_from_world(
        SparkGameWorld* world,
        SparkEngineContext* context,
        const SparkMatrix4* viewProjection,
        const SparkVector3* cameraPositionWorld,
        const SparkVector3* lightDirectionWorld,
        const SparkVector3* lightColor,
        float lightIntensity,
        const SparkVector3* ambientColor,
        int enableParticles,
        const SparkVector3* particleCameraRight,
        const SparkVector3* particleCameraUp,
        float sceneTimeSeconds,
        void* outParams,
        uint32_t outParamsByteSize,
        SparkSpriteSortMode spriteSortMode);
SPARK_SCRIPT_API void spark_scene_submit_standard_lit_from_world(
        SparkGameWorld* world,
        SparkEngineContext* context,
        const SparkMatrix4* viewProjection,
        const SparkVector3* cameraPositionWorld,
        const SparkVector3* lightDirectionWorld,
        const SparkVector3* lightColor,
        float lightIntensity,
        const SparkVector3* ambientColor,
        int enableParticles,
        const SparkVector3* particleCameraRight,
        const SparkVector3* particleCameraUp,
        float sceneTimeSeconds,
        SparkSpriteSortMode spriteSortMode,
        int ssaoEnabled);

/** Fill via <c>FillStandardLitSceneFromWorld</c> + <c>LitSceneSubmitOptions</c> (LitSceneSubmitter pipeline). */
SPARK_SCRIPT_API void spark_scene_fill_standard_lit_from_world_options(
        SparkGameWorld* world,
        SparkEngineContext* context,
        const SparkMatrix4* viewProjection,
        const SparkVector3* cameraPositionWorld,
        const SparkLitSceneSubmitOptions* options,
        void* outParams,
        uint32_t outParamsByteSize);

/** Submit with options bundle; <c>ssaoEnabled</c> applied after fill. */
SPARK_SCRIPT_API void spark_scene_submit_standard_lit_from_world_options(
        SparkGameWorld* world,
        SparkEngineContext* context,
        const SparkMatrix4* viewProjection,
        const SparkVector3* cameraPositionWorld,
        const SparkLitSceneSubmitOptions* options,
        int ssaoEnabled);

/**
 * Resolves main ECS camera into view/projection (mirrors <c>TryFillSceneCameraFromWorld</c>).
 * Returns 1 when an enabled camera exists.
 */
SPARK_SCRIPT_API int spark_scene_try_resolve_lit_camera(
        const SparkGameWorld* world,
        int framebufferWidth,
        int framebufferHeight,
        SparkMatrix4* outViewProjection,
        SparkVector3* outCameraPositionWorld,
        SparkVector3* outParticleCameraRight,
        SparkVector3* outParticleCameraUp);

/**
 * Resolves camera from world, fills via <c>LitSceneSubmitOptions</c>, and submits.
 * Returns 1 on success (see <c>SubmitStandardLitSceneFromWorldWithCamera</c>).
 */
SPARK_SCRIPT_API int spark_scene_submit_standard_lit_with_camera(
        SparkGameWorld* world,
        SparkEngineContext* context,
        const SparkLitSceneSubmitOptions* options,
        int ssaoEnabled);

/* --- UI (mirrors UiScene.hpp) --- */
SPARK_SCRIPT_API void spark_ui_process_canvases_input(
        SparkGameWorld* world,
        SparkInput* input,
        int framebufferWidth,
        int framebufferHeight);
SPARK_SCRIPT_API void spark_ui_paint_canvases(
        SparkGameWorld* world,
        void* params,
        uint32_t paramsByteSize,
        int framebufferWidth,
        int framebufferHeight);
SPARK_SCRIPT_API int spark_ui_consumes_game_pointer(void);

/* --- Math (mirrors Matrix4 helpers) --- */
SPARK_SCRIPT_API void spark_mat4_perspective_vulkan(
        SparkMatrix4* out,
        float verticalFovYRad,
        float aspect,
        float nearZ,
        float farZ);
SPARK_SCRIPT_API void spark_mat4_orthographic_vulkan(
        SparkMatrix4* out,
        float left,
        float right,
        float bottom,
        float top,
        float nearZ,
        float farZ);
SPARK_SCRIPT_API void spark_mat4_mul(SparkMatrix4* out, const SparkMatrix4* a, const SparkMatrix4* b);
SPARK_SCRIPT_API int spark_mat4_try_invert(SparkMatrix4* out, const SparkMatrix4* m);
SPARK_SCRIPT_API void spark_mat4_camera2d_view_projection(
        SparkMatrix4* out,
        float orthoHalfHeight,
        float aspect,
        const SparkVector3* cameraPositionWorld);
SPARK_SCRIPT_API void spark_camera2d_view_projection(
        const SparkCamera2D* camera,
        float framebufferWidth,
        float framebufferHeight,
        SparkMatrix4* out);
SPARK_SCRIPT_API void spark_camera2d_billboard_basis(
        const SparkCamera2D* camera,
        SparkVector3* outRight,
        SparkVector3* outUp);

/* --- GameObject --- */
SPARK_SCRIPT_API uint64_t spark_object_get_id(const SparkGameObject* object);
SPARK_SCRIPT_API int spark_object_get_name(const SparkGameObject* object, char* outUtf8, uint32_t outCapacity);
SPARK_SCRIPT_API void spark_object_set_name(SparkGameObject* object, const char* utf8Name);
/** Mirrors <c>Spark::GameObject::GetWorld</c>. */
SPARK_SCRIPT_API SparkGameWorld* spark_object_get_world(SparkGameObject* object);
SPARK_SCRIPT_API int spark_object_is_pending_destroy(const SparkGameObject* object);
SPARK_SCRIPT_API int spark_object_get_tag(const SparkGameObject* object, char* outUtf8, uint32_t outCapacity);
SPARK_SCRIPT_API void spark_object_set_tag(SparkGameObject* object, const char* utf8Tag);
SPARK_SCRIPT_API int spark_object_is_active_self(const SparkGameObject* object);
SPARK_SCRIPT_API void spark_object_set_active(SparkGameObject* object, int active);
SPARK_SCRIPT_API int spark_object_is_active_in_hierarchy(const SparkGameObject* object);
SPARK_SCRIPT_API SparkGameObject* spark_object_get_parent(const SparkGameObject* object);
SPARK_SCRIPT_API int spark_object_set_parent(SparkGameObject* object, SparkGameObject* newParent);
SPARK_SCRIPT_API uint32_t spark_object_get_child_count(const SparkGameObject* object);
SPARK_SCRIPT_API SparkGameObject* spark_object_get_child(const SparkGameObject* object, uint32_t childIndex);
SPARK_SCRIPT_API void spark_object_get_world_matrix(const SparkGameObject* object, SparkMatrix4* out);
/** Broadcasts to sibling components (mirrors <c>GameObject::EmitSignal</c>). @p payload may be null for an empty payload. */
SPARK_SCRIPT_API void spark_object_emit_signal(
        SparkGameObject* object,
        SparkSignalId id,
        const SparkSignalPayload* payload,
        SparkGameComponent* sender);

typedef void (*SparkSignalScriptCallbackFn)(
        void* userData,
        SparkGameObject* owner,
        SparkSignalId id,
        const SparkSignalPayload* payload);

/** Adds <c>ScriptSignalListenerComponent</c> (sibling signal receiver for managed callbacks). */
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_script_signal_listener(SparkGameObject* object);
/** Returns existing listener on @p object or adds one. */
SPARK_SCRIPT_API SparkGameComponent* spark_object_get_or_add_script_signal_listener(SparkGameObject* object);
SPARK_SCRIPT_API void spark_script_signal_listener_set_listen_signal(
        SparkGameComponent* listener,
        SparkSignalId id);
SPARK_SCRIPT_API SparkSignalId spark_script_signal_listener_get_listen_signal(
        const SparkGameComponent* listener);
SPARK_SCRIPT_API void spark_script_signal_listener_set_callback(
        SparkGameComponent* listener,
        SparkSignalScriptCallbackFn callback,
        void* userData);

SPARK_SCRIPT_API SparkGameObject* spark_world_find_game_object_with_tag(SparkGameWorld* world, const char* tag);
/** Like <c>FindGameObjectWithTag</c> with explicit inactive hierarchy inclusion. */
SPARK_SCRIPT_API SparkGameObject* spark_world_find_game_object_with_tag_ex(
        SparkGameWorld* world,
        const char* tag,
        int includeInactive);
SPARK_SCRIPT_API SparkGameObject* spark_world_find_game_object_by_name(
        SparkGameWorld* world,
        const char* utf8Name,
        int includeInactive);
/** Mirrors <c>GameWorld::SetParent</c> (child and optional parent must belong to @p world). */
SPARK_SCRIPT_API int spark_world_set_parent(
        SparkGameWorld* world,
        SparkGameObject* child,
        SparkGameObject* newParent);
SPARK_SCRIPT_API void spark_world_destroy_game_object_immediate(
        SparkGameWorld* world,
        SparkGameObject* object);
SPARK_SCRIPT_API void spark_world_pump_assets(SparkGameWorld* world);
SPARK_SCRIPT_API int spark_world_is_gltf_ready(SparkGameWorld* world, const char* path);
SPARK_SCRIPT_API int spark_world_is_skinned_gltf_ready(SparkGameWorld* world, const char* path);
SPARK_SCRIPT_API uint32_t spark_world_get_pending_asset_load_count(SparkGameWorld* world);
/** Writes up to @p capacity handles; returns total matches (may exceed @p capacity). */
SPARK_SCRIPT_API uint32_t spark_world_query_collect_by_tag(
        SparkGameWorld* world,
        const char* tag,
        int includeInactive,
        SparkGameObject** outObjects,
        uint32_t capacity);
/** Batched collect via <c>Spark::WorldQuery</c> (null @p outObjects counts only). */
SPARK_SCRIPT_API uint32_t spark_world_query_collect_filtered(
        SparkGameWorld* world,
        const SparkGameObjectQueryFilter* filter,
        SparkGameObject** outObjects,
        uint32_t capacity);

/* --- SceneManager (mirrors Spark::SceneManager on a GameWorld) --- */
SPARK_SCRIPT_API SparkSceneManager* spark_scene_manager_create(SparkGameWorld* world);
SPARK_SCRIPT_API void spark_scene_manager_destroy(SparkSceneManager* manager);
SPARK_SCRIPT_API uint64_t spark_scene_manager_load_from_file(
        SparkSceneManager* manager,
        const char* path,
        const SparkSceneLoadOptions* options);
SPARK_SCRIPT_API uint64_t spark_scene_manager_begin_load_async(
        SparkSceneManager* manager,
        const char* path,
        const SparkSceneLoadOptions* options);
SPARK_SCRIPT_API void spark_scene_manager_pump(SparkSceneManager* manager);
SPARK_SCRIPT_API int spark_scene_manager_is_scene_ready(
        SparkSceneManager* manager,
        uint64_t instanceId);
SPARK_SCRIPT_API int spark_scene_manager_has_scene_failed(
        SparkSceneManager* manager,
        uint64_t instanceId);
SPARK_SCRIPT_API void spark_scene_manager_unload_scene(SparkSceneManager* manager, uint64_t instanceId);
SPARK_SCRIPT_API void spark_scene_manager_unload_all_scenes(SparkSceneManager* manager);
SPARK_SCRIPT_API uint32_t spark_scene_manager_get_loaded_scene_count(SparkSceneManager* manager);
SPARK_SCRIPT_API uint64_t spark_scene_manager_load_at_spawn_point(
        SparkSceneManager* manager,
        const char* scenePath,
        const char* spawnPointName,
        SparkSceneSpawnPose* outSpawnPose,
        const SparkSceneLoadOptions* options);
/** Fills @p outResult and up to @p outRootsCapacity root object handles. Returns 0 when @p manager or @p prefabPath is null. */
SPARK_SCRIPT_API int spark_scene_manager_instantiate_prefab(
        SparkSceneManager* manager,
        const char* prefabPath,
        SparkGameObject* parent,
        const SparkVector3* position,
        const SparkQuaternion* rotation,
        const char* assetsRoot,
        int additive,
        int pumpUntilReady,
        SparkPrefabInstantiateResult* outResult,
        SparkGameObject** outRoots,
        uint32_t outRootsCapacity);

SPARK_SCRIPT_API SparkGameComponent* spark_object_try_get_component_by_kind(
        SparkGameObject* object,
        SparkComponentKind kind);
SPARK_SCRIPT_API SparkComponentKind spark_component_get_kind(const SparkGameComponent* component);
/** Adds a default-constructed component when supported for @p kind; otherwise returns null. */
SPARK_SCRIPT_API SparkGameComponent* spark_object_get_or_add_default_component(
        SparkGameObject* object,
        SparkComponentKind kind);
SPARK_SCRIPT_API SparkGameComponent* spark_object_get_or_add_transform(SparkGameObject* object);

/* --- Add components (mirrors GameObject::AddComponent) --- */
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_mesh(
        SparkGameObject* object,
        SparkSceneMeshSlot slot,
        const SparkVector3* albedo);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_material_lit(
        SparkGameObject* object,
        const char* textureKeyOrPath,
        const SparkVector3* tint);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_material_emissive(
        SparkGameObject* object,
        const SparkVector3* emissiveRgb,
        float emissiveIntensity);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_sprite(
        SparkGameObject* object,
        const char* textureKeyOrPath,
        const SparkVector4* tint,
        const SparkVector4* uvRect,
        int sortOrder);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_sprite_animator(SparkGameObject* object);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_sprite_2d_character_anim_fsm(SparkGameObject* object);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_character_3d_anim_fsm(SparkGameObject* object);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_tilemap(
        SparkGameObject* object,
        const char* atlasKeyOrPath,
        uint32_t mapWidth,
        uint32_t mapHeight,
        uint32_t atlasTilesU,
        uint32_t atlasTilesV,
        float tileWorldSize,
        int sortOrderBase);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_point_light(
        SparkGameObject* object,
        const SparkVector3* color,
        float intensity,
        float range);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_spot_light(
        SparkGameObject* object,
        const SparkVector3* color,
        float intensity,
        float range,
        float innerConeDegrees,
        float outerConeDegrees);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_sky(SparkGameObject* object, SparkSceneSkyMode mode);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_text_overlay(SparkGameObject* object);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_ui_canvas(SparkGameObject* object, int sortOrder);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_particle_emitter(SparkGameObject* object);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_vfx_player(SparkGameObject* object);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_box_collider_2d(
        SparkGameObject* object,
        const SparkVector2* halfExtents,
        const SparkVector2* offset);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_circle_collider_2d(
        SparkGameObject* object,
        float radius,
        const SparkVector2* offset);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_rigidbody_2d(
        SparkGameObject* object,
        SparkRigidbodyBodyType2D bodyType,
        float gravityScale);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_box_collider_3d(
        SparkGameObject* object,
        const SparkVector3* halfExtents,
        const SparkVector3* offset);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_sphere_collider_3d(
        SparkGameObject* object,
        float radius,
        const SparkVector3* offset);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_rigidbody_3d(SparkGameObject* object);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_collision_sphere(
        SparkGameObject* object,
        float radius,
        const SparkVector3* localCenter);
SPARK_SCRIPT_API int spark_object_add_skinned_character_from_gltf(
        SparkGameObject* object,
        SparkGameWorld* world,
        const char* gltfPath,
        SparkGameComponent** outSkinnedMesh,
        SparkGameComponent** outAnimator,
        SparkGameComponent** outMaterial);

/** Applies cached glTF material to the object's MaterialComponent (creates one if missing). */
SPARK_SCRIPT_API int spark_object_apply_gltf_prop_material(
        SparkGameObject* object,
        SparkGameWorld* world,
        const char* gltfPath,
        const char* overrideBaseColorTextureKeyOrPath);

/**
 * Computes uniform scale for ~@p targetHeightMeters from skinned mesh bind-space bounds (ARPG Fox-style avatars).
 */
SPARK_SCRIPT_API int spark_skinned_gltf_measure_avatar_layout(
        SparkGameWorld* world,
        const char* gltfPath,
        float targetHeightMeters,
        float* outUniformScale,
        SparkQuaternion* outBindFix,
        float* outFacingYawOffset,
        float* outFittedHeightMeters);

/* --- Transform --- */
SPARK_SCRIPT_API void spark_transform_get_translation(
        const SparkGameComponent* transform,
        SparkVector3* out);
SPARK_SCRIPT_API void spark_transform_set_translation(SparkGameComponent* transform, const SparkVector3* v);
SPARK_SCRIPT_API void spark_transform_set_rotation(SparkGameComponent* transform, const SparkQuaternion* q);
SPARK_SCRIPT_API void spark_transform_set_scale(SparkGameComponent* transform, const SparkVector3* s);
SPARK_SCRIPT_API void spark_transform_set_uniform_scale(SparkGameComponent* transform, float s);

SPARK_SCRIPT_API void spark_character_controller3_d_set_move_input(
        SparkGameComponent* component,
        const SparkVector3* worldVelocity);

/* --- Mesh --- */
SPARK_SCRIPT_API void spark_mesh_get_albedo(const SparkGameComponent* mesh, SparkVector3* out);
SPARK_SCRIPT_API void spark_mesh_set_albedo(SparkGameComponent* mesh, const SparkVector3* albedo);
SPARK_SCRIPT_API int spark_mesh_set_mesh_by_key(
        SparkGameComponent* mesh,
        SparkGameWorld* world,
        const char* meshKeyOrPath);

/* --- Material --- */
SPARK_SCRIPT_API void spark_material_set_tint(SparkGameComponent* material, const SparkVector3* tint);
SPARK_SCRIPT_API void spark_material_set_metallic(SparkGameComponent* material, float metallic);
SPARK_SCRIPT_API void spark_material_set_roughness(SparkGameComponent* material, float roughness);
SPARK_SCRIPT_API void spark_material_set_emissive(
        SparkGameComponent* material,
        const SparkVector3* rgb,
        float intensity);
SPARK_SCRIPT_API int spark_material_set_base_color_texture(
        SparkGameComponent* material,
        SparkGameWorld* world,
        const char* textureKeyOrPath);

/* --- Sprite --- */
SPARK_SCRIPT_API void spark_sprite_set_tint(SparkGameComponent* sprite, const SparkVector4* tint);
SPARK_SCRIPT_API void spark_sprite_set_uv_rect(SparkGameComponent* sprite, const SparkVector4* uvRect);
SPARK_SCRIPT_API void spark_sprite_set_sort_order(SparkGameComponent* sprite, int sortOrder);

/* --- Render layers / sorting groups --- */
SPARK_SCRIPT_API int spark_render_layer_register(const char* name, int sortingOrder);
SPARK_SCRIPT_API int spark_render_layer_find(const char* name);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_render_layer(
        SparkGameObject* object,
        const char* layerName,
        int orderInLayer);
SPARK_SCRIPT_API void spark_render_layer_set_order_in_layer(SparkGameComponent* layer, int orderInLayer);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_sorting_group(SparkGameObject* object, int sortingOrder);
SPARK_SCRIPT_API void spark_sorting_group_set_enabled(SparkGameComponent* group, int enabled);
SPARK_SCRIPT_API void spark_sorting_group_set_sorting_order(SparkGameComponent* group, int sortingOrder);
SPARK_SCRIPT_API void spark_sorting_group_set_sort_at_root_world_y(SparkGameComponent* group, int enabled);

/* --- Camera2D / rigs --- */
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_camera_2d(
        SparkGameObject* object,
        float halfExtentY,
        int priority);
SPARK_SCRIPT_API void spark_camera_2d_set_half_extent_y(SparkGameComponent* camera, float halfExtentY);
SPARK_SCRIPT_API void spark_camera_2d_set_clip_planes(SparkGameComponent* camera, float nearZ, float farZ);
SPARK_SCRIPT_API void spark_camera_2d_set_priority(SparkGameComponent* camera, int priority);
SPARK_SCRIPT_API void spark_camera_2d_set_enabled(SparkGameComponent* camera, int enabled);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_camera_2d_rig(SparkGameObject* object);
SPARK_SCRIPT_API void spark_camera_2d_rig_set_mode(SparkGameComponent* rig, int mode);
SPARK_SCRIPT_API void spark_camera_2d_rig_set_target(SparkGameComponent* rig, SparkGameObject* target);
SPARK_SCRIPT_API void spark_camera_2d_rig_set_target_offset(
        SparkGameComponent* rig,
        const SparkVector3* offset);
SPARK_SCRIPT_API void spark_camera_2d_rig_set_follow_smooth_rate(SparkGameComponent* rig, float rate);
SPARK_SCRIPT_API void spark_camera_2d_rig_set_look_ahead_scale(SparkGameComponent* rig, float scale);
SPARK_SCRIPT_API void spark_camera_2d_rig_set_bounds(
        SparkGameComponent* rig,
        int useBounds,
        const SparkVector2* boundsMin,
        const SparkVector2* boundsMax);
SPARK_SCRIPT_API void spark_camera_2d_rig_tick(
        SparkGameComponent* rig,
        SparkGameObject* owner,
        float deltaSeconds,
        float framebufferAspect);

/* --- Tilemap --- */
SPARK_SCRIPT_API void spark_tilemap_set_tile(
        SparkGameComponent* tilemap,
        uint32_t x,
        uint32_t y,
        uint16_t tileId);

/* --- Lights --- */
SPARK_SCRIPT_API void spark_point_light_set_color(SparkGameComponent* light, const SparkVector3* color);
SPARK_SCRIPT_API void spark_point_light_set_intensity(SparkGameComponent* light, float intensity);
SPARK_SCRIPT_API void spark_point_light_set_range(SparkGameComponent* light, float range);
SPARK_SCRIPT_API void spark_point_light_set_enabled(SparkGameComponent* light, int enabled);
SPARK_SCRIPT_API void spark_spot_light_set_color(SparkGameComponent* light, const SparkVector3* color);
SPARK_SCRIPT_API void spark_spot_light_set_intensity(SparkGameComponent* light, float intensity);
SPARK_SCRIPT_API void spark_spot_light_set_range(SparkGameComponent* light, float range);
SPARK_SCRIPT_API void spark_spot_light_set_cones(
        SparkGameComponent* light,
        float innerConeDegrees,
        float outerConeDegrees);
SPARK_SCRIPT_API void spark_spot_light_set_enabled(SparkGameComponent* light, int enabled);

/* --- Sky --- */
SPARK_SCRIPT_API void spark_sky_set_mode(SparkGameComponent* sky, SparkSceneSkyMode mode);
SPARK_SCRIPT_API void spark_sky_set_tint(SparkGameComponent* sky, const SparkVector3* tint);
SPARK_SCRIPT_API void spark_sky_set_enabled(SparkGameComponent* sky, int enabled);

/* --- Text overlay --- */
SPARK_SCRIPT_API void spark_text_overlay_set_text(SparkGameComponent* text, const char* utf8);
SPARK_SCRIPT_API void spark_text_overlay_set_screen_position(SparkGameComponent* text, float x, float y);
SPARK_SCRIPT_API void spark_text_overlay_set_font_size_pixels(SparkGameComponent* text, float px);
SPARK_SCRIPT_API void spark_text_overlay_set_color(SparkGameComponent* text, const SparkVector3* rgb);
SPARK_SCRIPT_API void spark_text_overlay_set_alpha(SparkGameComponent* text, float alpha);
SPARK_SCRIPT_API void spark_text_overlay_set_visible(SparkGameComponent* text, int visible);

/* --- UI canvas --- */
SPARK_SCRIPT_API void spark_ui_canvas_set_enabled(SparkGameComponent* canvas, int enabled);
SPARK_SCRIPT_API void spark_ui_canvas_set_sort_order(SparkGameComponent* canvas, int sortOrder);
SPARK_SCRIPT_API void spark_ui_canvas_clear_root(SparkGameComponent* canvas);

/* --- Rigidbody 2D / 3D --- */
SPARK_SCRIPT_API void spark_rigidbody_2d_get_velocity(const SparkGameComponent* body, SparkVector2* out);
SPARK_SCRIPT_API void spark_rigidbody_2d_set_velocity(SparkGameComponent* body, const SparkVector2* v);
SPARK_SCRIPT_API int spark_rigidbody_2d_is_grounded(const SparkGameComponent* body);
SPARK_SCRIPT_API void spark_rigidbody_3d_get_velocity(const SparkGameComponent* body, SparkVector3* out);
SPARK_SCRIPT_API void spark_rigidbody_3d_set_velocity(SparkGameComponent* body, const SparkVector3* v);
SPARK_SCRIPT_API void spark_rigidbody_3d_get_angular_velocity(const SparkGameComponent* body, SparkVector3* out);
SPARK_SCRIPT_API void spark_rigidbody_3d_set_angular_velocity(SparkGameComponent* body, const SparkVector3* v);
SPARK_SCRIPT_API void spark_rigidbody_3d_set_linear_damping(SparkGameComponent* body, float v);
SPARK_SCRIPT_API void spark_rigidbody_3d_set_angular_damping(SparkGameComponent* body, float v);
SPARK_SCRIPT_API void spark_rigidbody_3d_set_restitution(SparkGameComponent* body, float v);
SPARK_SCRIPT_API void spark_rigidbody_3d_set_inverse_mass(SparkGameComponent* body, float inverseMass);

/* --- Collision filter helpers (mirrors CollisionFilter2D) --- */
SPARK_SCRIPT_API uint16_t spark_collision_filter_2d_layer_bit(uint32_t layerIndex);
SPARK_SCRIPT_API uint16_t spark_collision_filter_2d_all_layers_mask(void);
SPARK_SCRIPT_API uint16_t spark_collision_filter_2d_default_category(void);

/* --- 2D physics queries (mirrors PhysicsQueries2D.hpp) --- */
SPARK_SCRIPT_API uint32_t spark_physics_query_overlap_circle_world_2d(
        SparkGameWorld* world,
        float centerX,
        float centerY,
        float radius,
        const SparkPhysicsQueryFilter2D* filter,
        SparkPhysicsQueryHit2D* outHits,
        uint32_t maxHits,
        float cellWorldSize);
SPARK_SCRIPT_API uint32_t spark_physics_query_overlap_arc_world_statics_2d(
        SparkGameWorld* world,
        float originX,
        float originY,
        float radius,
        float dirX,
        float dirY,
        float halfAngleRadians,
        const SparkPhysicsQueryFilter2D* filter,
        SparkPhysicsQueryHit2D* outHits,
        uint32_t maxHits,
        float cellWorldSize);

/* --- Box collider 2D --- */
SPARK_SCRIPT_API void spark_box_collider_2d_set_is_trigger(SparkGameComponent* collider, int isTrigger);
SPARK_SCRIPT_API void spark_box_collider_2d_set_half_extents(SparkGameComponent* collider, const SparkVector2* halfExtents);
SPARK_SCRIPT_API void spark_box_collider_2d_set_category_bits(SparkGameComponent* collider, uint16_t bits);
SPARK_SCRIPT_API void spark_box_collider_2d_set_mask_bits(SparkGameComponent* collider, uint16_t bits);

/* --- Circle collider 2D --- */
SPARK_SCRIPT_API void spark_circle_collider_2d_set_is_trigger(SparkGameComponent* collider, int isTrigger);
SPARK_SCRIPT_API void spark_circle_collider_2d_set_radius(SparkGameComponent* collider, float radius);
SPARK_SCRIPT_API void spark_circle_collider_2d_set_category_bits(SparkGameComponent* collider, uint16_t bits);
SPARK_SCRIPT_API void spark_circle_collider_2d_set_mask_bits(SparkGameComponent* collider, uint16_t bits);

/* --- Animator (mirrors AnimatorComponent) --- */
SPARK_SCRIPT_API uint32_t spark_animator_get_clip_index(const SparkGameComponent* animator);
SPARK_SCRIPT_API float spark_animator_get_time_seconds(const SparkGameComponent* animator);
SPARK_SCRIPT_API float spark_animator_get_speed(const SparkGameComponent* animator);
SPARK_SCRIPT_API void spark_animator_set_clip_index(SparkGameComponent* animator, uint32_t clipIndex);
SPARK_SCRIPT_API void spark_animator_set_speed(SparkGameComponent* animator, float speed);
SPARK_SCRIPT_API void spark_animator_set_time_seconds(SparkGameComponent* animator, float timeSeconds);
SPARK_SCRIPT_API uint32_t spark_animator_get_clip_count(const SparkGameComponent* animator);
SPARK_SCRIPT_API uint32_t spark_animator_get_loop_mode(const SparkGameComponent* animator);
SPARK_SCRIPT_API void spark_animator_set_loop_mode(SparkGameComponent* animator, uint32_t loopMode);
SPARK_SCRIPT_API int spark_animator_is_clip_finished(const SparkGameComponent* animator);
SPARK_SCRIPT_API void spark_animator_set_clip_index_with_crossfade(
        SparkGameComponent* animator,
        uint32_t clipIndex,
        float crossfadeDurationSec);
SPARK_SCRIPT_API void spark_animator_set_locomotion_blend(
        SparkGameComponent* animator,
        uint32_t clipA,
        uint32_t clipB,
        float blend01);
SPARK_SCRIPT_API void spark_animator_clear_locomotion_blend(SparkGameComponent* animator);
SPARK_SCRIPT_API int spark_animator_is_locomotion_blending(const SparkGameComponent* animator);
SPARK_SCRIPT_API float spark_animator_get_locomotion_blend01(const SparkGameComponent* animator);
SPARK_SCRIPT_API uint32_t spark_animator_get_locomotion_blend_clip_a(const SparkGameComponent* animator);
SPARK_SCRIPT_API uint32_t spark_animator_get_locomotion_blend_clip_b(const SparkGameComponent* animator);
SPARK_SCRIPT_API int spark_animator_is_crossfading(const SparkGameComponent* animator);
SPARK_SCRIPT_API float spark_animator_get_crossfade_blend01(const SparkGameComponent* animator);
SPARK_SCRIPT_API int32_t spark_animator_find_clip_index_by_name(const SparkGameComponent* animator, const char* name);
SPARK_SCRIPT_API int spark_animator_get_clip_name(
        const SparkGameComponent* animator,
        uint32_t clipIndex,
        char* outUtf8,
        uint32_t outCapacity);

/* --- Sprite animator (2D flipbook) --- */
SPARK_SCRIPT_API void spark_sprite_animator_set_uniform_grid(
        SparkGameComponent* animator,
        uint32_t columns,
        uint32_t rows);
SPARK_SCRIPT_API void spark_sprite_animator_clear_clips(SparkGameComponent* animator);
SPARK_SCRIPT_API void spark_sprite_animator_add_clip(
        SparkGameComponent* animator,
        const SparkSpriteAnimationClip* clip);
SPARK_SCRIPT_API void spark_sprite_animator_set_clip_index(SparkGameComponent* animator, uint32_t clipIndex);
SPARK_SCRIPT_API uint32_t spark_sprite_animator_get_clip_index(const SparkGameComponent* animator);
SPARK_SCRIPT_API uint32_t spark_sprite_animator_get_clip_count(const SparkGameComponent* animator);
SPARK_SCRIPT_API int spark_sprite_animator_is_current_clip_finished(const SparkGameComponent* animator);
SPARK_SCRIPT_API void spark_sprite_animator_compute_uniform_grid_uv(
        uint32_t columns,
        uint32_t rows,
        uint32_t linearFrame,
        SparkVector4* outUvRect);

/* --- Sprite2D character animation FSM --- */
SPARK_SCRIPT_API void spark_sprite_2d_fsm_set_locomotion_clips(
        SparkGameComponent* fsm,
        uint32_t idleClipIndex,
        uint32_t moveClipIndex);
SPARK_SCRIPT_API void spark_sprite_2d_fsm_set_combat_clips(
        SparkGameComponent* fsm,
        uint32_t attackClipIndex,
        uint32_t hurtClipIndex);
SPARK_SCRIPT_API void spark_sprite_2d_fsm_set_move_speed_threshold(SparkGameComponent* fsm, float worldUnits);
SPARK_SCRIPT_API void spark_sprite_2d_fsm_set_locomotion_source(
        SparkGameComponent* fsm,
        SparkSprite2DAnimLocomotionSource source);
SPARK_SCRIPT_API void spark_sprite_2d_fsm_request_hurt(SparkGameComponent* fsm);
SPARK_SCRIPT_API void spark_sprite_2d_fsm_request_attack(SparkGameComponent* fsm);

/* --- 3D character animation FSM --- */
SPARK_SCRIPT_API void spark_char_3d_fsm_set_locomotion_clips(
        SparkGameComponent* fsm,
        uint32_t idleClipIndex,
        uint32_t walkClipIndex,
        uint32_t runClipIndex);
SPARK_SCRIPT_API void spark_char_3d_fsm_configure_locomotion_from_skeleton(
        SparkGameComponent* fsm,
        const SparkGameComponent* animator,
        uint32_t walkClipFallback);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_attack_clip(SparkGameComponent* fsm, uint32_t attackClipIndex);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_combat_clips(
        SparkGameComponent* fsm,
        uint32_t attackClipIndex,
        uint32_t hurtClipIndex,
        uint32_t staggerClipIndex,
        uint32_t deathClipIndex);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_hurt_clip(SparkGameComponent* fsm, uint32_t hurtClipIndex);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_stagger_clip(SparkGameComponent* fsm, uint32_t staggerClipIndex);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_death_clip(SparkGameComponent* fsm, uint32_t deathClipIndex);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_walk_speed_threshold(SparkGameComponent* fsm, float metersPerSecond);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_run_speed_threshold(SparkGameComponent* fsm, float metersPerSecond);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_crossfade_duration(SparkGameComponent* fsm, float seconds);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_locomotion_driving_enabled(SparkGameComponent* fsm, int enabled);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_locomotion_input(SparkGameComponent* fsm, int moving, int sprint);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_manual_clip(
        SparkGameComponent* fsm,
        uint32_t clipIndex,
        uint32_t loopMode);
SPARK_SCRIPT_API void spark_char_3d_fsm_clear_manual_clip(SparkGameComponent* fsm);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_locomotion_blend_enabled(SparkGameComponent* fsm, int enabled);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_combat_blackboard_int_slot(SparkGameComponent* fsm, size_t slotOrMax);
SPARK_SCRIPT_API void spark_char_3d_fsm_request_hurt(SparkGameComponent* fsm);
SPARK_SCRIPT_API void spark_char_3d_fsm_request_attack(SparkGameComponent* fsm);
SPARK_SCRIPT_API void spark_char_3d_fsm_request_stagger(SparkGameComponent* fsm);
SPARK_SCRIPT_API void spark_char_3d_fsm_request_death(SparkGameComponent* fsm);
SPARK_SCRIPT_API int spark_char_3d_fsm_is_dead(const SparkGameComponent* fsm);
SPARK_SCRIPT_API void spark_char_3d_fsm_set_locomotion_analog_speed(SparkGameComponent* fsm, float speedMetersPerSecond);

/* --- Animation events (3D) --- */
typedef struct SparkAnimationEventPayload {
    const char* eventName;
    uint32_t clipIndex;
    float timeSeconds;
} SparkAnimationEventPayload;

typedef void (*SparkAnimationEventCallbackFn)(
        void* userData,
        SparkGameObject* owner,
        const SparkAnimationEventPayload* payload);

SPARK_SCRIPT_API SparkGameComponent* spark_object_add_animation_event_receiver(SparkGameObject* object);
SPARK_SCRIPT_API void spark_anim_event_receiver_clear_markers(SparkGameComponent* receiver);
SPARK_SCRIPT_API void spark_anim_event_receiver_import_from_skeleton(
        SparkGameComponent* receiver,
        const SparkGameComponent* animator);
SPARK_SCRIPT_API void spark_anim_event_receiver_set_callback(
        SparkGameComponent* receiver,
        SparkAnimationEventCallbackFn callback,
        void* userData);

/* --- Attachment socket (3D) --- */
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_attachment_socket(SparkGameObject* object);
SPARK_SCRIPT_API void spark_attachment_socket_set_source_object(
        SparkGameComponent* socket,
        SparkGameObject* sourceObject);
SPARK_SCRIPT_API void spark_attachment_socket_set_attached_object(
        SparkGameComponent* socket,
        SparkGameObject* attachedObject);
SPARK_SCRIPT_API void spark_attachment_socket_set_joint_index(SparkGameComponent* socket, uint32_t jointIndex);
SPARK_SCRIPT_API int spark_attachment_socket_set_joint_by_name_pattern(
        SparkGameComponent* socket,
        const char* substring);
SPARK_SCRIPT_API void spark_attachment_socket_set_local_offset(
        SparkGameComponent* socket,
        const SparkVector3* offset);
SPARK_SCRIPT_API void spark_attachment_socket_set_enabled(SparkGameComponent* socket, int enabled);

/* --- Particle emitter (subset) --- */
SPARK_SCRIPT_API void spark_particle_emitter_set_enabled(SparkGameComponent* emitter, int enabled);
SPARK_SCRIPT_API void spark_particle_emitter_set_rate(SparkGameComponent* emitter, float particlesPerSecond);
SPARK_SCRIPT_API void spark_particle_emitter_set_max_particles(SparkGameComponent* emitter, int maxParticles);

SPARK_SCRIPT_API void spark_vfx_play(
        SparkGameWorld* world,
        const char* assetKeyOrBuiltin,
        float worldX,
        float worldY,
        float worldZ);
SPARK_SCRIPT_API void spark_vfx_player_set_asset_key(SparkGameComponent* player, const char* assetKey);
SPARK_SCRIPT_API void spark_vfx_player_play(SparkGameObject* object, SparkGameComponent* player);
SPARK_SCRIPT_API void spark_vfx_player_play_once(SparkGameObject* object, SparkGameComponent* player);
SPARK_SCRIPT_API void spark_vfx_player_stop(SparkGameObject* object, SparkGameComponent* player);

/* --- Wind / foliage (F0–F2) --- */
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_wind_environment(SparkGameObject* object);

SPARK_SCRIPT_API SparkGameComponent* spark_object_add_foliage_instanced_mesh(SparkGameObject* object);
SPARK_SCRIPT_API void spark_foliage_instanced_set_enabled(SparkGameComponent* foliage, int enabled);
SPARK_SCRIPT_API int spark_foliage_instanced_get_enabled(const SparkGameComponent* foliage);
SPARK_SCRIPT_API int spark_foliage_instanced_set_blade_mesh_key(
        SparkGameComponent* foliage,
        SparkGameWorld* world,
        const char* meshKeyOrPath);
SPARK_SCRIPT_API int spark_foliage_instanced_set_albedo_texture_key(
        SparkGameComponent* foliage,
        SparkGameWorld* world,
        const char* textureKeyOrPath);
SPARK_SCRIPT_API void spark_foliage_instanced_get_albedo_tint(const SparkGameComponent* foliage, SparkVector3* outRgb);
SPARK_SCRIPT_API void spark_foliage_instanced_set_albedo_tint(SparkGameComponent* foliage, const SparkVector3* rgb);
SPARK_SCRIPT_API float spark_foliage_instanced_get_alpha_cutoff(const SparkGameComponent* foliage);
SPARK_SCRIPT_API void spark_foliage_instanced_set_alpha_cutoff(SparkGameComponent* foliage, float value);
SPARK_SCRIPT_API float spark_foliage_instanced_get_wind_bend_scale(const SparkGameComponent* foliage);
SPARK_SCRIPT_API void spark_foliage_instanced_set_wind_bend_scale(SparkGameComponent* foliage, float scale);
SPARK_SCRIPT_API void spark_foliage_instanced_configure_grid(
        SparkGameComponent* foliage,
        int columns,
        int rows,
        float spacingMeters);
SPARK_SCRIPT_API void spark_foliage_instanced_configure_grid_within_square(
        SparkGameComponent* foliage,
        float halfExtentMeters,
        float spacingMeters,
        float edgeMarginMeters);

SPARK_SCRIPT_API SparkGameComponent* spark_object_add_terrain(
        SparkGameObject* object,
        int subdivX,
        int subdivZ,
        float halfExtentX,
        float halfExtentZ,
        float heightScale,
        const SparkVector3* meshAlbedoRgb);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_directional_light(
        SparkGameObject* object,
        const SparkVector3* colorRgb,
        float intensity);
SPARK_SCRIPT_API SparkGameComponent* spark_object_add_sound_cue(SparkGameObject* object);

SPARK_SCRIPT_API SparkGameComponent* spark_object_add_grass_field(SparkGameObject* object);
SPARK_SCRIPT_API int spark_grass_field_set_blade_mesh_key(
        SparkGameComponent* grass,
        SparkGameWorld* world,
        const char* meshKeyOrPath);
SPARK_SCRIPT_API int spark_grass_field_set_albedo_texture_key(
        SparkGameComponent* grass,
        SparkGameWorld* world,
        const char* textureKeyOrPath);

/* --- Platformer combat helpers (manual; not catalog-driven) --- */
SPARK_SCRIPT_API void spark_projectile2_d_activate(
        SparkGameComponent* projectile,
        const SparkVector2* worldPosition,
        const SparkVector2* velocity,
        SparkGameObject* instigator);
SPARK_SCRIPT_API void spark_projectile2_d_set_target_filter(
        SparkGameComponent* projectile,
        const SparkPhysicsQueryFilter2D* filter);
SPARK_SCRIPT_API void spark_animation_hitbox2_d_set_query_filter(
        SparkGameComponent* hitbox,
        const SparkPhysicsQueryFilter2D* filter);
SPARK_SCRIPT_API void spark_damage_zone2_d_set_target_filter(
        SparkGameComponent* zone,
        const SparkPhysicsQueryFilter2D* filter);

#include "spark/scripting/SparkInteropComponentBindings.generated.h"

#ifdef __cplusplus
}
#endif

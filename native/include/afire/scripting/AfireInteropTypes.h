#pragma once

/**
 * Blittable types mirroring Afire C++ math / scene enums (layout must match managed mirrors).
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AfireVector2 {
    float x;
    float y;
} AfireVector2;

typedef struct AfireVector3 {
    float x;
    float y;
    float z;
} AfireVector3;

typedef struct AfireVector4 {
    float x;
    float y;
    float z;
    float w;
} AfireVector4;

typedef struct AfireQuaternion {
    float x;
    float y;
    float z;
    float w;
} AfireQuaternion;

/** Column-major 4x4 — mirrors Afire::Matrix4. */
typedef struct AfireMatrix4 {
    float m[16];
} AfireMatrix4;

/** Mirrors SceneMeshSlot. */
typedef enum AfireSceneMeshSlot {
    AfireSceneMeshSlot_UnitCube = 0,
    AfireSceneMeshSlot_GroundPlane = 1,
    AfireSceneMeshSlot_Custom = 2,
} AfireSceneMeshSlot;

/** Mirrors SceneSkyMode. */
typedef enum AfireSceneSkyMode {
    AfireSceneSkyMode_None = 0,
    AfireSceneSkyMode_Box = 1,
    AfireSceneSkyMode_Dome = 2,
    AfireSceneSkyMode_Plane = 3,
} AfireSceneSkyMode;

/** Mirrors SceneSpriteSortMode. */
typedef enum AfireSpriteSortMode {
    AfireSpriteSortMode_SortOrderOnly = 0,
    AfireSpriteSortMode_SortOrderThenWorldY = 1,
} AfireSpriteSortMode;

/** Mirrors Afire::ScenePartitionKind (Octree → native OctTree). */
typedef enum AfireScenePartitionKind {
    AfireScenePartitionKind_None = 0,
    AfireScenePartitionKind_BruteForce = 1,
    AfireScenePartitionKind_AxisAlignedBinarySpacePartition = 2,
    AfireScenePartitionKind_Octree = 3,
    AfireScenePartitionKind_QuadTree = 4,
    AfireScenePartitionKind_BoundingVolumeHierarchy = 5,
} AfireScenePartitionKind;

/** Mirrors Afire::LitSceneSubmitOptions (C++ <c>afire/scene/submit/LitSceneSubmitOptions.hpp</c>). */
typedef struct AfireLitSceneSubmitOptions {
    AfireVector3 lightDirectionWorld;
    AfireVector3 lightColor;
    float lightIntensity;
    AfireVector3 ambientColor;
    int enableParticles;
    AfireVector3 particleCameraRight;
    AfireVector3 particleCameraUp;
    float sceneTimeSeconds;
    AfireSpriteSortMode spriteSortMode;
    /** When non-zero, uses <c>IEngineContext::TryGetScene()</c> for frustum cull (LitSceneSubmitter path). */
    int useSceneFrustumCulling;
} AfireLitSceneSubmitOptions;

/** Mirrors Afire::GameFlowState. */
typedef enum AfireGameFlowState {
    AfireGameFlowState_Intro = 0,
    AfireGameFlowState_Playing = 1,
    AfireGameFlowState_Paused = 2,
    AfireGameFlowState_Victory = 3,
    AfireGameFlowState_Defeat = 4,
} AfireGameFlowState;

/** Mirrors Afire::GameFlowTriggerSource. */
typedef enum AfireGameFlowTriggerSource {
    AfireGameFlowTriggerSource_TriggerEnter = 0,
    AfireGameFlowTriggerSource_Died = 1,
    AfireGameFlowTriggerSource_OnGameState = 2,
} AfireGameFlowTriggerSource;

/** Mirrors Afire::ParallaxAxisMode. */
typedef enum AfireParallaxAxisMode {
    AfireParallaxAxisMode_Horizontal = 0,
    AfireParallaxAxisMode_Both = 1,
} AfireParallaxAxisMode;

/** Mirrors Afire::ParallaxDriftMode. */
typedef enum AfireParallaxDriftMode {
    AfireParallaxDriftMode_None = 0,
    AfireParallaxDriftMode_SineHorizontal = 1,
} AfireParallaxDriftMode;

/** Mirrors RigidbodyBodyType2D. */
typedef enum AfireRigidbodyBodyType2D {
    AfireRigidbodyBodyType2D_Kinematic = 0,
    AfireRigidbodyBodyType2D_Static = 1,
    AfireRigidbodyBodyType2D_Dynamic = 2,
} AfireRigidbodyBodyType2D;

/** Mirrors PhysicsWorld2DSettings. */
typedef struct AfirePhysicsWorld2DSettings {
    float gravityY;
    float maxFallSpeed;
    int resolveDynamicVsDynamic;
} AfirePhysicsWorld2DSettings;

/** Mirrors Afire::Camera2D (subset for scripting). */
typedef struct AfireCamera2D {
    AfireVector3 position;
    float rotationRad;
    float halfExtentY;
    float clipNearZ;
    float clipFarZ;
} AfireCamera2D;

/** Mirrors Afire::SpriteAnimationClip. */
typedef struct AfireSpriteAnimationClip {
    uint32_t firstFrame;
    uint32_t frameCount;
    float framesPerSecond;
    int loop;
} AfireSpriteAnimationClip;

/** Mirrors Afire::AnimLoopMode. */
typedef enum AfireAnimLoopMode {
    AfireAnimLoopMode_Loop = 0,
    AfireAnimLoopMode_Once = 1,
    AfireAnimLoopMode_Hold = 2,
} AfireAnimLoopMode;

/** Mirrors Afire::Sprite2DAnimLocomotionSource. */
typedef enum AfireSprite2DAnimLocomotionSource {
    AfireSprite2DAnimLocomotionSource_HorizontalAbsVelX = 0,
    AfireSprite2DAnimLocomotionSource_SpeedSq = 1,
} AfireSprite2DAnimLocomotionSource;

/** Result of <c>afire_world_register_platformer2d_demo_textures</c> (Kenney paths under assets/). */
typedef struct AfirePlatformer2DAssetsInfo {
    int usingKenneyTilesheet;
    int usingKenneyPlayerAtlas;
    int usingKenneyGem;
    uint32_t playerAtlasColumns;
    uint32_t enemyAtlasColumns;
} AfirePlatformer2DAssetsInfo;

/** Result of <c>afire_world_register_space_invaders2d_art</c>. */
typedef struct AfireSpaceInvaders2DArtInfo {
    int usingBundledShipArt;
    int usingBundledProjectileArt;
    uint32_t shipCols;
    uint32_t shipRows;
    uint32_t projectileCols;
    uint32_t projectileRows;
} AfireSpaceInvaders2DArtInfo;

/** Mirrors Afire::TerrainGeneratorSettings for demo terrain setup. */
typedef struct AfireTerrainGeneratorSettings {
    int32_t subdivX;
    int32_t subdivZ;
    float halfExtentX;
    float halfExtentZ;
    float heightScale;
    float noiseScale;
    int32_t octaves;
    float persistence;
    float lacunarity;
    uint32_t seed;
    float worldUnitsPerTextureRepeat;
} AfireTerrainGeneratorSettings;

typedef struct AfireGameObject AfireGameObject;

/** Mirrors <c>Afire::PhysicsQueryFilter2D</c>. */
typedef struct AfirePhysicsQueryFilter2D {
    uint16_t queryCategoryBits;
    uint16_t queryMaskBits;
    int hitSolids;
    int hitTriggers;
} AfirePhysicsQueryFilter2D;

/** Mirrors <c>Afire::PhysicsQueryHit2D</c>. */
typedef struct AfirePhysicsQueryHit2D {
    uint32_t staticColliderIndex;
    AfireGameObject* owner;
} AfirePhysicsQueryHit2D;

/** Mirrors Afire::CharacterController3DSettings (subset used by script games). */
typedef struct AfireCharacterController3DSettings {
    float gravityY;
    float maxFallSpeed;
    int slideIterations;
    int sweepBinaryIterations;
    float broadPhaseCellSize;
} AfireCharacterController3DSettings;

/** Mirrors Afire::SignalPayload. */
typedef struct AfireSignalPayload {
    const void* ptr;
    uint64_t a;
    uint64_t b;
} AfireSignalPayload;

/** Mirrors Afire::SignalId (engine-reserved values; game code uses AfireSignalId_UserBase + n). */
typedef enum AfireSignalId {
    AfireSignalId_None = 0,
    AfireSignalId_TransformChanged = 1,
    AfireSignalId_MeshDirty = 2,
    AfireSignalId_CollisionBoundsDirty = 3,
    AfireSignalId_Physics2DTriggerOverlap = 4,
    AfireSignalId_Physics3DTriggerEnter = 5,
    AfireSignalId_Physics3DTriggerExit = 6,
    AfireSignalId_AnimationEvent = 7,
    AfireSignalId_DamageApplied = 8,
    AfireSignalId_Died = 9,
    AfireSignalId_Physics2DTriggerEnter = 10,
    AfireSignalId_Physics2DTriggerExit = 11,
    AfireSignalId_Physics2DTriggerStay = 12,
    AfireSignalId_SpriteAnimationEvent = 13,
    AfireSignalId_InputActionTriggered = 14,
    AfireSignalId_GameStateChanged = 15,
    AfireSignalId_ItemCollected = 16,
    AfireSignalId_Physics3DTriggerStay = 17,
    AfireSignalId_Physics3DContact = 18,
    AfireSignalId_UserBase = 0x10000,
} AfireSignalId;

#include "afire/scripting/AfireInteropComponentKinds.h"

/** Mirrors <c>Afire::GameObjectQueryFilter</c> (subset for batched world queries). */
typedef struct AfireGameObjectQueryFilter {
    int includeInactive;
    int rootsOnly;
    uint64_t sceneInstanceId;
    const char* tagEquals;
    AfireComponentKind requiredComponent;
} AfireGameObjectQueryFilter;

/** Mirrors Afire::SceneLoadOptions (subset for scripting). */
typedef struct AfireSceneLoadOptions {
    const char* assetsRoot;
    int additive;
    const char* sceneNameUtf8;
} AfireSceneLoadOptions;

/** Mirrors Afire::SceneSpawnPose. */
typedef struct AfireSceneSpawnPose {
    int found;
    AfireVector3 position;
    AfireQuaternion rotation;
    AfireGameObject* spawnObject;
} AfireSceneSpawnPose;

/** Summary of Afire::PrefabInstantiateResult (root handles via separate out array). */
typedef struct AfirePrefabInstantiateResult {
    uint64_t instanceId;
    int ready;
    uint32_t rootCount;
} AfirePrefabInstantiateResult;

#ifdef __cplusplus
}
#endif

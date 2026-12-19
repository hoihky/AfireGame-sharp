#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"
#include "afire/scene/material/GltfMaterial.hpp"

#include "afire/animation/Skeleton.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/ecs/components/physics/2d/BoxCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/CircleCollider2DComponent.hpp"
#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/ecs/components/physics/2d/CircleCollider2DComponent.hpp"
#include "afire/ecs/components/physics/CollisionComponent.hpp"
#include "afire/ecs/components/ui/UiCanvasComponent.hpp"
#include "afire/ui/core/UiElementBase.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/components/rendering/VfxPlayerComponent.hpp"
#include "afire/ecs/components/lighting/PointLightComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/components/rendering/SkyComponent.hpp"
#include "afire/scene/assets/GameWorldAssetCache.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Constants.hpp"

#include <algorithm>
#include <cmath>
#include "afire/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "afire/ecs/components/lighting/SpotLightComponent.hpp"
#include "afire/ecs/components/animation/Character3DAnimFsmComponent.hpp"
#include "afire/ecs/components/animation/AnimationEventReceiverComponent.hpp"
#include "afire/ecs/components/animation/AttachmentSocketComponent.hpp"
#include "afire/ecs/components/animation/Sprite2DCharacterAnimFsmComponent.hpp"
#include "afire/ecs/components/camera/Camera2DComponent.hpp"
#include "afire/ecs/components/camera/Camera2DRigComponent.hpp"
#include "afire/ecs/components/rendering/RenderLayerComponent.hpp"
#include "afire/ecs/components/rendering/SortingGroupComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/rendering/TerrainComponent.hpp"
#include "afire/ecs/components/lighting/DirectionalLightComponent.hpp"
#include "afire/ecs/components/audio/SoundCueComponent.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/scene/submit/RenderLayerRegistry.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scripting/AfireInteropInternal.hpp"

#include <cstring>

using namespace Afire::Scripting;

namespace {

Afire::SceneMeshSlot ToCppMeshSlot(const AfireSceneMeshSlot slot) {
    return static_cast<Afire::SceneMeshSlot>(static_cast<std::uint8_t>(slot));
}

Afire::SceneSkyMode ToCppSkyMode(const AfireSceneSkyMode mode) {
    return static_cast<Afire::SceneSkyMode>(static_cast<std::uint8_t>(mode));
}

Afire::GameObject* ToObject(AfireGameObject* object) {
    return reinterpret_cast<Afire::GameObject*>(object);
}

Afire::GameWorld* ToWorld(AfireGameWorld* world) {
    return reinterpret_cast<Afire::GameWorld*>(world);
}

}  // namespace

extern "C" {

int afire_object_get_name(const AfireGameObject* object, char* outUtf8, const std::uint32_t outCapacity) {
    if (object == nullptr || outUtf8 == nullptr || outCapacity == 0) {
        return 0;
    }
    const char* name = ToObject(const_cast<AfireGameObject*>(object))->GetName().CStr();
    if (name == nullptr) {
        outUtf8[0] = '\0';
        return 0;
    }
    const std::size_t len = std::strlen(name);
    const std::size_t copy = (len < outCapacity - 1) ? len : (outCapacity - 1);
    std::memcpy(outUtf8, name, copy);
    outUtf8[copy] = '\0';
    return static_cast<int>(copy);
}

void afire_object_set_name(AfireGameObject* object, const char* utf8Name) {
    if (object == nullptr) {
        return;
    }
    ToObject(object)->GetName() = utf8Name != nullptr ? Afire::Utf8String(utf8Name) : Afire::Utf8String();
}

AfireGameWorld* afire_object_get_world(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameWorld*>(&ToObject(object)->GetWorld());
}

int afire_object_is_pending_destroy(const AfireGameObject* object) {
    if (object == nullptr) {
        return 0;
    }
    return ToObject(const_cast<AfireGameObject*>(object))->IsPendingDestroy() ? 1 : 0;
}

int afire_object_get_tag(const AfireGameObject* object, char* outUtf8, const std::uint32_t outCapacity) {
    if (object == nullptr || outUtf8 == nullptr || outCapacity == 0) {
        return 0;
    }
    const char* tag = ToObject(const_cast<AfireGameObject*>(object))->GetTag().CStr();
    if (tag == nullptr) {
        outUtf8[0] = '\0';
        return 0;
    }
    const std::size_t len = std::strlen(tag);
    const std::size_t copy = (len < outCapacity - 1) ? len : (outCapacity - 1);
    std::memcpy(outUtf8, tag, copy);
    outUtf8[copy] = '\0';
    return static_cast<int>(copy);
}

void afire_object_set_tag(AfireGameObject* object, const char* utf8Tag) {
    if (object == nullptr) {
        return;
    }
    ToObject(object)->SetTag(utf8Tag != nullptr ? utf8Tag : "");
}

int afire_object_is_active_self(const AfireGameObject* object) {
    if (object == nullptr) {
        return 0;
    }
    return ToObject(const_cast<AfireGameObject*>(object))->IsActiveSelf() ? 1 : 0;
}

void afire_object_set_active(AfireGameObject* object, const int active) {
    if (object == nullptr) {
        return;
    }
    ToObject(object)->SetActive(active != 0);
}

int afire_object_is_active_in_hierarchy(const AfireGameObject* object) {
    if (object == nullptr) {
        return 0;
    }
    return ToObject(const_cast<AfireGameObject*>(object))->IsActiveInHierarchy() ? 1 : 0;
}

AfireGameObject* afire_object_get_parent(const AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameObject*>(ToObject(const_cast<AfireGameObject*>(object))->GetParent());
}

int afire_object_set_parent(AfireGameObject* object, AfireGameObject* newParent) {
    if (object == nullptr) {
        return 0;
    }
    Afire::GameObject* parent = newParent != nullptr ? ToObject(newParent) : nullptr;
    return ToObject(object)->SetParent(parent) ? 1 : 0;
}

std::uint32_t afire_object_get_child_count(const AfireGameObject* object) {
    if (object == nullptr) {
        return 0;
    }
    return static_cast<std::uint32_t>(
            ToObject(const_cast<AfireGameObject*>(object))->GetChildren().GetSize());
}

AfireGameObject* afire_object_get_child(const AfireGameObject* object, const std::uint32_t childIndex) {
    if (object == nullptr) {
        return nullptr;
    }
    const Afire::Array<Afire::GameObject*>& children =
            ToObject(const_cast<AfireGameObject*>(object))->GetChildren();
    if (childIndex >= children.GetSize()) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameObject*>(children[childIndex]);
}

void afire_object_get_world_matrix(const AfireGameObject* object, AfireMatrix4* out) {
    if (object == nullptr || out == nullptr) {
        return;
    }
    *out = Afire::Scripting::FromMatrix4(
            ToObject(const_cast<AfireGameObject*>(object))->GetWorldMatrix());
}

AfireGameComponent* afire_object_get_or_add_transform(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    Afire::GameObject* o = ToObject(object);
    if (Afire::TransformComponent* existing = o->GetComponent<Afire::TransformComponent>()) {
        return reinterpret_cast<AfireGameComponent*>(existing);
    }
    return reinterpret_cast<AfireGameComponent*>(o->AddComponent<Afire::TransformComponent>());
}

AfireGameComponent* afire_object_add_mesh(
        AfireGameObject* object,
        const AfireSceneMeshSlot slot,
        const AfireVector3* albedo) {
    if (object == nullptr || albedo == nullptr) {
        return nullptr;
    }
    Afire::SharedPtr<Afire::Mesh> empty{};
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::MeshComponent>(
            empty, ToCppMeshSlot(slot), ToVector3(*albedo)));
}

AfireGameComponent* afire_object_add_material_lit(
        AfireGameObject* object,
        const char* textureKeyOrPath,
        const AfireVector3* tint) {
    if (object == nullptr || tint == nullptr) {
        return nullptr;
    }
    Afire::SharedPtr<Afire::Texture2D> tex{};
    if (textureKeyOrPath != nullptr) {
        tex = ToObject(object)->GetWorld().Assets().TryGetTextureByKeyOrPath(textureKeyOrPath);
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::MaterialComponent>(tex, ToVector3(*tint)));
}

AfireGameComponent* afire_object_add_material_emissive(
        AfireGameObject* object,
        const AfireVector3* emissiveRgb,
        const float emissiveIntensity) {
    if (object == nullptr || emissiveRgb == nullptr) {
        return nullptr;
    }
    auto* mat = ToObject(object)->AddComponent<Afire::MaterialComponent>();
    mat->SetEmissive(ToVector3(*emissiveRgb), emissiveIntensity);
    return reinterpret_cast<AfireGameComponent*>(mat);
}

AfireGameComponent* afire_object_add_sprite(
        AfireGameObject* object,
        const char* textureKeyOrPath,
        const AfireVector4* tint,
        const AfireVector4* uvRect,
        const int sortOrder) {
    if (object == nullptr || tint == nullptr || uvRect == nullptr) {
        return nullptr;
    }
    Afire::SharedPtr<Afire::Texture2D> tex{};
    if (textureKeyOrPath != nullptr) {
        tex = ToObject(object)->GetWorld().Assets().TryGetTextureByKeyOrPath(textureKeyOrPath);
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::SpriteComponent>(
            tex, ToVector4(*tint), ToVector4(*uvRect), sortOrder));
}

AfireGameComponent* afire_object_add_sprite_animator(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::SpriteAnimatorComponent>());
}

AfireGameComponent* afire_object_add_sprite_2d_character_anim_fsm(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::Sprite2DCharacterAnimFsmComponent>());
}

AfireGameComponent* afire_object_add_character_3d_anim_fsm(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::Character3DAnimFsmComponent>());
}

AfireGameComponent* afire_object_add_tilemap(
        AfireGameObject* object,
        const char* atlasKeyOrPath,
        const std::uint32_t mapWidth,
        const std::uint32_t mapHeight,
        const std::uint32_t atlasTilesU,
        const std::uint32_t atlasTilesV,
        const float tileWorldSize,
        const int sortOrderBase) {
    if (object == nullptr) {
        return nullptr;
    }
    Afire::SharedPtr<Afire::Texture2D> atlas{};
    if (atlasKeyOrPath != nullptr) {
        atlas = ToObject(object)->GetWorld().Assets().TryGetTextureByKeyOrPath(atlasKeyOrPath);
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::TilemapComponent>(
            atlas, mapWidth, mapHeight, atlasTilesU, atlasTilesV, tileWorldSize, sortOrderBase));
}

AfireGameComponent* afire_object_add_point_light(
        AfireGameObject* object,
        const AfireVector3* color,
        const float intensity,
        const float range) {
    if (object == nullptr || color == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::PointLightComponent>(
            ToVector3(*color), intensity, range));
}

AfireGameComponent* afire_object_add_spot_light(
        AfireGameObject* object,
        const AfireVector3* color,
        const float intensity,
        const float range,
        const float innerConeDegrees,
        const float outerConeDegrees) {
    if (object == nullptr || color == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::SpotLightComponent>(
            ToVector3(*color), intensity, range, innerConeDegrees, outerConeDegrees));
}

AfireGameComponent* afire_object_add_sky(AfireGameObject* object, const AfireSceneSkyMode mode) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::SkyComponent>(ToCppSkyMode(mode)));
}

AfireGameComponent* afire_object_add_text_overlay(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::TextOverlayComponent>());
}

AfireGameComponent* afire_object_add_ui_canvas(AfireGameObject* object, const int sortOrder) {
    if (object == nullptr) {
        return nullptr;
    }
    auto* canvas = ToObject(object)->AddComponent<Afire::UiCanvasComponent>();
    canvas->SetSortOrder(sortOrder);
    return reinterpret_cast<AfireGameComponent*>(canvas);
}

AfireGameComponent* afire_object_add_particle_emitter(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::ParticleEmitterComponent>());
}

AfireGameComponent* afire_object_add_vfx_player(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::VfxPlayerComponent>());
}

AfireGameComponent* afire_object_add_box_collider_2d(
        AfireGameObject* object,
        const AfireVector2* halfExtents,
        const AfireVector2* offset) {
    if (object == nullptr || halfExtents == nullptr) {
        return nullptr;
    }
    const Afire::Vector2 off = offset != nullptr ? ToVector2(*offset) : Afire::Vector2::Zero;
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::BoxCollider2DComponent>(
            ToVector2(*halfExtents), off));
}

AfireGameComponent* afire_object_add_circle_collider_2d(
        AfireGameObject* object,
        const float radius,
        const AfireVector2* offset) {
    if (object == nullptr) {
        return nullptr;
    }
    const Afire::Vector2 off = offset != nullptr ? ToVector2(*offset) : Afire::Vector2::Zero;
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::CircleCollider2DComponent>(radius, off));
}

AfireGameComponent* afire_object_add_rigidbody_2d(
        AfireGameObject* object,
        const AfireRigidbodyBodyType2D bodyType,
        const float gravityScale) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::Rigidbody2DComponent>(
            static_cast<Afire::RigidbodyBodyType2D>(static_cast<std::uint8_t>(bodyType)), gravityScale));
}

AfireGameComponent* afire_object_add_box_collider_3d(
        AfireGameObject* object,
        const AfireVector3* halfExtents,
        const AfireVector3* offset) {
    if (object == nullptr || halfExtents == nullptr) {
        return nullptr;
    }
    const Afire::Vector3 off = offset != nullptr ? ToVector3(*offset) : Afire::Vector3::Zero;
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::BoxCollider3DComponent>(
            ToVector3(*halfExtents), off));
}

AfireGameComponent* afire_object_add_sphere_collider_3d(
        AfireGameObject* object,
        const float radius,
        const AfireVector3* offset) {
    if (object == nullptr) {
        return nullptr;
    }
    const Afire::Vector3 off = offset != nullptr ? ToVector3(*offset) : Afire::Vector3::Zero;
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::SphereCollider3DComponent>(radius, off));
}

AfireGameComponent* afire_object_add_rigidbody_3d(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::Rigidbody3DComponent>());
}

AfireGameComponent* afire_object_add_collision_sphere(
        AfireGameObject* object,
        const float radius,
        const AfireVector3* localCenter) {
    if (object == nullptr) {
        return nullptr;
    }
    const Afire::Vector3 center = localCenter != nullptr ? ToVector3(*localCenter) : Afire::Vector3::Zero;
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::CollisionComponent>(radius, center));
}

int afire_object_add_skinned_character_from_gltf(
        AfireGameObject* object,
        AfireGameWorld* world,
        const char* gltfPath,
        AfireGameComponent** outSkinnedMesh,
        AfireGameComponent** outAnimator,
        AfireGameComponent** outMaterial) {
    if (object == nullptr || world == nullptr || gltfPath == nullptr) {
        return 0;
    }
    const Afire::SkinnedGltfAsset asset = ToWorld(world)->Assets().LoadSkinnedGltf(gltfPath);
    if (!asset.mesh) {
        return 0;
    }
    Afire::GameObject* o = ToObject(object);
    auto* fsm = o->AddComponent<Afire::Character3DAnimFsmComponent>();
    auto* smc = o->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);
    auto* anim = o->AddComponent<Afire::AnimatorComponent>(asset.skeleton, asset.walkClipIndex, 1.0F);
    fsm->ConfigureLocomotionFromSkeleton(*asset.skeleton, asset.walkClipIndex);
    auto* mat = o->AddComponent<Afire::MaterialComponent>();
    Afire::ApplyGltfMaterialDesc(*mat, asset.PrimaryMaterial());
    if (Afire::TransformComponent* tr = o->GetComponent<Afire::TransformComponent>()) {
        tr->SetRotation(asset.bindUpAlignment);
    }
    if (outSkinnedMesh != nullptr) {
        *outSkinnedMesh = reinterpret_cast<AfireGameComponent*>(smc);
    }
    if (outAnimator != nullptr) {
        *outAnimator = reinterpret_cast<AfireGameComponent*>(anim);
    }
    if (outMaterial != nullptr) {
        *outMaterial = reinterpret_cast<AfireGameComponent*>(mat);
    }
    return 1;
}

int afire_object_apply_gltf_prop_material(
        AfireGameObject* object,
        AfireGameWorld* world,
        const char* gltfPath,
        const char* overrideBaseColorTextureKeyOrPath) {
    if (object == nullptr || world == nullptr || gltfPath == nullptr) {
        return 0;
    }
    Afire::GameObject* go = ToObject(object);
    Afire::GameWorld* cppWorld = ToWorld(world);
    Afire::GltfAsset asset{};
    if (!cppWorld->Assets().AwaitGltf(gltfPath, asset)) {
        return 0;
    }
    Afire::MaterialComponent* mat = go->GetComponent<Afire::MaterialComponent>();
    if (mat == nullptr) {
        mat = go->AddComponent<Afire::MaterialComponent>();
    }
    Afire::ApplyGltfMaterialDesc(*mat, asset.PrimaryMaterial());
    if (overrideBaseColorTextureKeyOrPath != nullptr && overrideBaseColorTextureKeyOrPath[0] != '\0') {
        Afire::SharedPtr<Afire::Texture2D> tex =
                cppWorld->Assets().TryGetTextureByKeyOrPath(overrideBaseColorTextureKeyOrPath);
        if (tex) {
            mat->SetBaseColorTexture(tex);
        }
    }
    mat->SetMetallic(0.05F);
    mat->SetRoughness(0.82F);
    return 1;
}

int afire_skinned_gltf_measure_avatar_layout(
        AfireGameWorld* world,
        const char* gltfPath,
        const float targetHeightMeters,
        float* outUniformScale,
        AfireQuaternion* outBindFix,
        float* outFacingYawOffset,
        float* outFittedHeightMeters) {
    if (world == nullptr || gltfPath == nullptr || outUniformScale == nullptr || outBindFix == nullptr ||
        outFacingYawOffset == nullptr || outFittedHeightMeters == nullptr) {
        return 0;
    }
    const Afire::SkinnedGltfAsset asset = ToWorld(world)->Assets().LoadSkinnedGltf(gltfPath);
    if (!asset.mesh) {
        return 0;
    }
    const Afire::Quaternion bindFix = asset.bindUpAlignment.Normalized();
    *outBindFix = FromQuaternion(bindFix);
    *outFacingYawOffset = asset.bindFacingYawOffset;

    Afire::Vector3 alignedMin{};
    Afire::Vector3 alignedMax{};
    bool haveBounds = false;
    const Afire::Array<Afire::SkinnedMesh::Vertex>& vertices = asset.mesh->GetVertices();
    if (!vertices.IsEmpty()) {
        haveBounds = true;
        bool first = true;
        for (std::size_t vi = 0; vi < vertices.GetSize(); ++vi) {
            const Afire::Vector3 p = bindFix.RotateVector(vertices[vi].position);
            if (first) {
                alignedMin = p;
                alignedMax = p;
                first = false;
            } else {
                alignedMin.x = std::min(alignedMin.x, p.x);
                alignedMin.y = std::min(alignedMin.y, p.y);
                alignedMin.z = std::min(alignedMin.z, p.z);
                alignedMax.x = std::max(alignedMax.x, p.x);
                alignedMax.y = std::max(alignedMax.y, p.y);
                alignedMax.z = std::max(alignedMax.z, p.z);
            }
        }
    }

    float scale = 0.04F;
    if (haveBounds) {
        const float h = std::max(1.0e-4F, alignedMax.y - alignedMin.y);
        scale = targetHeightMeters / h;
    }
    *outUniformScale = scale;
    *outFittedHeightMeters = haveBounds ? (alignedMax.y - alignedMin.y) * scale : targetHeightMeters;
    return 1;
}

void afire_character_controller3_d_set_move_input(
        AfireGameComponent* component,
        const AfireVector3* worldVelocity) {
    auto* self = Afire::Scripting::AsComponent<Afire::CharacterController3DComponent>(
            component,
            Afire::ComponentKind::CharacterController3D);
    if (self == nullptr || worldVelocity == nullptr) {
        return;
    }
    self->SetMoveInput(Afire::Scripting::ToVector3(*worldVelocity));
}

void afire_transform_get_translation(const AfireGameComponent* transform, AfireVector3* out) {
    const auto* tr = AsComponent<const Afire::TransformComponent>(transform, Afire::ComponentKind::Transform);
    if (tr == nullptr || out == nullptr) {
        return;
    }
    *out = FromVector3(tr->GetLocalTransform().translation);
}

void afire_transform_set_translation(AfireGameComponent* transform, const AfireVector3* v) {
    auto* tr = AsComponent<Afire::TransformComponent>(transform, Afire::ComponentKind::Transform);
    if (tr == nullptr || v == nullptr) {
        return;
    }
    tr->SetTranslation(ToVector3(*v));
}

void afire_transform_set_rotation(AfireGameComponent* transform, const AfireQuaternion* q) {
    auto* tr = AsComponent<Afire::TransformComponent>(transform, Afire::ComponentKind::Transform);
    if (tr == nullptr || q == nullptr) {
        return;
    }
    tr->SetRotation(ToQuaternion(*q));
}

void afire_transform_set_scale(AfireGameComponent* transform, const AfireVector3* s) {
    auto* tr = AsComponent<Afire::TransformComponent>(transform, Afire::ComponentKind::Transform);
    if (tr == nullptr || s == nullptr) {
        return;
    }
    tr->SetScale(ToVector3(*s));
}

void afire_transform_set_uniform_scale(AfireGameComponent* transform, const float s) {
    auto* tr = AsComponent<Afire::TransformComponent>(transform, Afire::ComponentKind::Transform);
    if (tr == nullptr) {
        return;
    }
    tr->SetUniformScale(s);
}

void afire_mesh_get_albedo(const AfireGameComponent* mesh, AfireVector3* out) {
    const auto* mc = AsComponent<const Afire::MeshComponent>(mesh, Afire::ComponentKind::Mesh);
    if (mc == nullptr || out == nullptr) {
        return;
    }
    *out = FromVector3(mc->GetAlbedo());
}

void afire_mesh_set_albedo(AfireGameComponent* mesh, const AfireVector3* albedo) {
    auto* mc = AsComponent<Afire::MeshComponent>(mesh, Afire::ComponentKind::Mesh);
    if (mc == nullptr || albedo == nullptr) {
        return;
    }
    mc->SetAlbedo(ToVector3(*albedo));
}

int afire_mesh_set_mesh_by_key(AfireGameComponent* mesh, AfireGameWorld* world, const char* meshKeyOrPath) {
    auto* mc = AsComponent<Afire::MeshComponent>(mesh, Afire::ComponentKind::Mesh);
    if (mc == nullptr || world == nullptr || meshKeyOrPath == nullptr) {
        return 0;
    }
    Afire::SharedPtr<Afire::Mesh> resolved = ToWorld(world)->Assets().TryGetMeshByKeyOrPath(meshKeyOrPath);
    if (!resolved) {
        return 0;
    }
    mc->SetMesh(resolved);
    return 1;
}

void afire_material_set_tint(AfireGameComponent* material, const AfireVector3* tint) {
    auto* mat = AsComponent<Afire::MaterialComponent>(material, Afire::ComponentKind::Material);
    if (mat == nullptr || tint == nullptr) {
        return;
    }
    mat->SetTint(ToVector3(*tint));
}

void afire_material_set_metallic(AfireGameComponent* material, const float metallic) {
    auto* mat = AsComponent<Afire::MaterialComponent>(material, Afire::ComponentKind::Material);
    if (mat != nullptr) {
        mat->SetMetallic(metallic);
    }
}

void afire_material_set_roughness(AfireGameComponent* material, const float roughness) {
    auto* mat = AsComponent<Afire::MaterialComponent>(material, Afire::ComponentKind::Material);
    if (mat != nullptr) {
        mat->SetRoughness(roughness);
    }
}

void afire_material_set_emissive(AfireGameComponent* material, const AfireVector3* rgb, const float intensity) {
    auto* mat = AsComponent<Afire::MaterialComponent>(material, Afire::ComponentKind::Material);
    if (mat == nullptr || rgb == nullptr) {
        return;
    }
    mat->SetEmissive(ToVector3(*rgb), intensity);
}

int afire_material_set_base_color_texture(
        AfireGameComponent* material,
        AfireGameWorld* world,
        const char* textureKeyOrPath) {
    auto* mat = AsComponent<Afire::MaterialComponent>(material, Afire::ComponentKind::Material);
    if (mat == nullptr || world == nullptr || textureKeyOrPath == nullptr) {
        return 0;
    }
    Afire::SharedPtr<Afire::Texture2D> tex = ToWorld(world)->Assets().TryGetTextureByKeyOrPath(textureKeyOrPath);
    if (!tex) {
        return 0;
    }
    mat->SetBaseColorTexture(tex);
    return 1;
}

void afire_sprite_set_tint(AfireGameComponent* sprite, const AfireVector4* tint) {
    auto* sc = AsComponent<Afire::SpriteComponent>(sprite, Afire::ComponentKind::Sprite);
    if (sc == nullptr || tint == nullptr) {
        return;
    }
    sc->SetTint(ToVector4(*tint));
}

void afire_sprite_set_uv_rect(AfireGameComponent* sprite, const AfireVector4* uvRect) {
    auto* sc = AsComponent<Afire::SpriteComponent>(sprite, Afire::ComponentKind::Sprite);
    if (sc == nullptr || uvRect == nullptr) {
        return;
    }
    sc->SetUvRect(ToVector4(*uvRect));
}

void afire_sprite_set_sort_order(AfireGameComponent* sprite, const int sortOrder) {
    auto* sc = AsComponent<Afire::SpriteComponent>(sprite, Afire::ComponentKind::Sprite);
    if (sc != nullptr) {
        sc->SetSortOrder(sortOrder);
    }
}

int afire_render_layer_register(const char* name, const int sortingOrder) {
    const Afire::RenderLayerId id =
            Afire::RenderLayerRegistry::Instance().RegisterLayer(name, static_cast<std::int16_t>(sortingOrder));
    return id == Afire::kInvalidRenderLayerId ? -1 : static_cast<int>(id);
}

int afire_render_layer_find(const char* name) {
    const Afire::RenderLayerId id = Afire::RenderLayerRegistry::Instance().FindLayerIdByName(name);
    return id == Afire::kInvalidRenderLayerId ? -1 : static_cast<int>(id);
}

AfireGameComponent* afire_object_add_render_layer(
        AfireGameObject* object,
        const char* layerName,
        const int orderInLayer) {
    if (object == nullptr || layerName == nullptr) {
        return nullptr;
    }
    Afire::RenderLayerRegistry& registry = Afire::RenderLayerRegistry::Instance();
    Afire::RenderLayerId layerId = registry.FindLayerIdByName(layerName);
    if (layerId == Afire::kInvalidRenderLayerId) {
        layerId = registry.RegisterLayer(layerName, 0);
    }
    if (layerId == Afire::kInvalidRenderLayerId) {
        return nullptr;
    }
    auto* layer = ToObject(object)->AddComponent<Afire::RenderLayerComponent>(layerId, orderInLayer);
    return reinterpret_cast<AfireGameComponent*>(layer);
}

void afire_render_layer_set_order_in_layer(AfireGameComponent* layer, const int orderInLayer) {
    auto* rl = AsComponent<Afire::RenderLayerComponent>(layer, Afire::ComponentKind::RenderLayer);
    if (rl != nullptr) {
        rl->SetOrderInLayer(orderInLayer);
    }
}

AfireGameComponent* afire_object_add_sorting_group(AfireGameObject* object, const int sortingOrder) {
    if (object == nullptr) {
        return nullptr;
    }
    auto* group = ToObject(object)->AddComponent<Afire::SortingGroupComponent>(sortingOrder);
    return reinterpret_cast<AfireGameComponent*>(group);
}

void afire_sorting_group_set_enabled(AfireGameComponent* group, const int enabled) {
    auto* sg = AsComponent<Afire::SortingGroupComponent>(group, Afire::ComponentKind::SortingGroup);
    if (sg != nullptr) {
        sg->SetEnabled(enabled != 0);
    }
}

void afire_sorting_group_set_sorting_order(AfireGameComponent* group, const int sortingOrder) {
    auto* sg = AsComponent<Afire::SortingGroupComponent>(group, Afire::ComponentKind::SortingGroup);
    if (sg != nullptr) {
        sg->SetSortingOrder(sortingOrder);
    }
}

void afire_sorting_group_set_sort_at_root_world_y(AfireGameComponent* group, const int enabled) {
    auto* sg = AsComponent<Afire::SortingGroupComponent>(group, Afire::ComponentKind::SortingGroup);
    if (sg != nullptr) {
        sg->SetSortAtRootWorldY(enabled != 0);
    }
}

AfireGameComponent* afire_object_add_camera_2d(
        AfireGameObject* object,
        const float halfExtentY,
        const int priority) {
    if (object == nullptr) {
        return nullptr;
    }
    auto* cam = ToObject(object)->AddComponent<Afire::Camera2DComponent>();
    cam->SetHalfExtentY(halfExtentY);
    cam->SetPriority(priority);
    return reinterpret_cast<AfireGameComponent*>(cam);
}

void afire_camera_2d_set_half_extent_y(AfireGameComponent* camera, const float halfExtentY) {
    auto* cam = AsComponent<Afire::Camera2DComponent>(camera, Afire::ComponentKind::Camera2D);
    if (cam != nullptr) {
        cam->SetHalfExtentY(halfExtentY);
    }
}

void afire_camera_2d_set_clip_planes(AfireGameComponent* camera, const float nearZ, const float farZ) {
    auto* cam = AsComponent<Afire::Camera2DComponent>(camera, Afire::ComponentKind::Camera2D);
    if (cam != nullptr) {
        cam->SetClipNearZ(nearZ);
        cam->SetClipFarZ(farZ);
    }
}

void afire_camera_2d_set_priority(AfireGameComponent* camera, const int priority) {
    auto* cam = AsComponent<Afire::Camera2DComponent>(camera, Afire::ComponentKind::Camera2D);
    if (cam != nullptr) {
        cam->SetPriority(priority);
    }
}

void afire_camera_2d_set_enabled(AfireGameComponent* camera, const int enabled) {
    auto* cam = AsComponent<Afire::Camera2DComponent>(camera, Afire::ComponentKind::Camera2D);
    if (cam != nullptr) {
        cam->SetEnabled(enabled != 0);
    }
}

AfireGameComponent* afire_object_add_camera_2d_rig(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::Camera2DRigComponent>());
}

void afire_camera_2d_rig_set_mode(AfireGameComponent* rig, const int mode) {
    auto* r = AsComponent<Afire::Camera2DRigComponent>(rig, Afire::ComponentKind::Camera2DRig);
    if (r != nullptr) {
        r->SetMode(static_cast<Afire::Camera2DRigMode>(static_cast<std::uint8_t>(mode)));
    }
}

void afire_camera_2d_rig_set_target(AfireGameComponent* rig, AfireGameObject* target) {
    auto* r = AsComponent<Afire::Camera2DRigComponent>(rig, Afire::ComponentKind::Camera2DRig);
    if (r != nullptr) {
        r->SetTarget(reinterpret_cast<Afire::GameObject*>(target));
    }
}

void afire_camera_2d_rig_set_target_offset(AfireGameComponent* rig, const AfireVector3* offset) {
    if (offset == nullptr) {
        return;
    }
    auto* r = AsComponent<Afire::Camera2DRigComponent>(rig, Afire::ComponentKind::Camera2DRig);
    if (r != nullptr) {
        r->SetTargetOffset(ToVector3(*offset));
    }
}

void afire_camera_2d_rig_set_follow_smooth_rate(AfireGameComponent* rig, const float rate) {
    auto* r = AsComponent<Afire::Camera2DRigComponent>(rig, Afire::ComponentKind::Camera2DRig);
    if (r != nullptr) {
        r->SetFollowSmoothRate(rate);
    }
}

void afire_camera_2d_rig_set_look_ahead_scale(AfireGameComponent* rig, const float scale) {
    auto* r = AsComponent<Afire::Camera2DRigComponent>(rig, Afire::ComponentKind::Camera2DRig);
    if (r != nullptr) {
        r->SetLookAheadScale(scale);
    }
}

void afire_camera_2d_rig_set_bounds(
        AfireGameComponent* rig,
        const int useBounds,
        const AfireVector2* boundsMin,
        const AfireVector2* boundsMax) {
    auto* r = AsComponent<Afire::Camera2DRigComponent>(rig, Afire::ComponentKind::Camera2DRig);
    if (r == nullptr) {
        return;
    }
    r->SetUseBounds(useBounds != 0);
    if (boundsMin != nullptr) {
        r->SetBoundsMin(ToVector2(*boundsMin));
    }
    if (boundsMax != nullptr) {
        r->SetBoundsMax(ToVector2(*boundsMax));
    }
}

void afire_camera_2d_rig_tick(
        AfireGameComponent* rig,
        AfireGameObject* owner,
        const float deltaSeconds,
        const float framebufferAspect) {
    auto* r = AsComponent<Afire::Camera2DRigComponent>(rig, Afire::ComponentKind::Camera2DRig);
    Afire::GameObject* ownerObj = ToObject(owner);
    if (r == nullptr || ownerObj == nullptr) {
        return;
    }
    Afire::Camera2DRigComponent::Tick(*r, *ownerObj, deltaSeconds, framebufferAspect);
}

void afire_tilemap_set_tile(
        AfireGameComponent* tilemap,
        const std::uint32_t x,
        const std::uint32_t y,
        const std::uint16_t tileId) {
    auto* tm = AsComponent<Afire::TilemapComponent>(tilemap, Afire::ComponentKind::Tilemap);
    if (tm != nullptr) {
        tm->SetTile(x, y, tileId);
    }
}

void afire_point_light_set_color(AfireGameComponent* light, const AfireVector3* color) {
    auto* pl = AsComponent<Afire::PointLightComponent>(light, Afire::ComponentKind::PointLight);
    if (pl == nullptr || color == nullptr) {
        return;
    }
    pl->SetColor(ToVector3(*color));
}

void afire_point_light_set_intensity(AfireGameComponent* light, const float intensity) {
    auto* pl = AsComponent<Afire::PointLightComponent>(light, Afire::ComponentKind::PointLight);
    if (pl != nullptr) {
        pl->SetIntensity(intensity);
    }
}

void afire_point_light_set_range(AfireGameComponent* light, const float range) {
    auto* pl = AsComponent<Afire::PointLightComponent>(light, Afire::ComponentKind::PointLight);
    if (pl != nullptr) {
        pl->SetRange(range);
    }
}

void afire_point_light_set_enabled(AfireGameComponent* light, const int enabled) {
    auto* pl = AsComponent<Afire::PointLightComponent>(light, Afire::ComponentKind::PointLight);
    if (pl != nullptr) {
        pl->SetEnabled(enabled != 0);
    }
}

void afire_spot_light_set_color(AfireGameComponent* light, const AfireVector3* color) {
    auto* sl = AsComponent<Afire::SpotLightComponent>(light, Afire::ComponentKind::SpotLight);
    if (sl == nullptr || color == nullptr) {
        return;
    }
    sl->SetColor(ToVector3(*color));
}

void afire_spot_light_set_intensity(AfireGameComponent* light, const float intensity) {
    auto* sl = AsComponent<Afire::SpotLightComponent>(light, Afire::ComponentKind::SpotLight);
    if (sl != nullptr) {
        sl->SetIntensity(intensity);
    }
}

void afire_spot_light_set_range(AfireGameComponent* light, const float range) {
    auto* sl = AsComponent<Afire::SpotLightComponent>(light, Afire::ComponentKind::SpotLight);
    if (sl != nullptr) {
        sl->SetRange(range);
    }
}

void afire_spot_light_set_cones(
        AfireGameComponent* light,
        const float innerConeDegrees,
        const float outerConeDegrees) {
    auto* sl = AsComponent<Afire::SpotLightComponent>(light, Afire::ComponentKind::SpotLight);
    if (sl != nullptr) {
        sl->SetInnerConeDegrees(innerConeDegrees);
        sl->SetOuterConeDegrees(outerConeDegrees);
    }
}

void afire_spot_light_set_enabled(AfireGameComponent* light, const int enabled) {
    auto* sl = AsComponent<Afire::SpotLightComponent>(light, Afire::ComponentKind::SpotLight);
    if (sl != nullptr) {
        sl->SetEnabled(enabled != 0);
    }
}

void afire_sky_set_mode(AfireGameComponent* sky, const AfireSceneSkyMode mode) {
    auto* sc = AsComponent<Afire::SkyComponent>(sky, Afire::ComponentKind::Sky);
    if (sc != nullptr) {
        sc->SetSkyMode(ToCppSkyMode(mode));
    }
}

void afire_sky_set_tint(AfireGameComponent* sky, const AfireVector3* tint) {
    auto* sc = AsComponent<Afire::SkyComponent>(sky, Afire::ComponentKind::Sky);
    if (sc == nullptr || tint == nullptr) {
        return;
    }
    sc->SetTint(ToVector3(*tint));
}

void afire_sky_set_enabled(AfireGameComponent* sky, const int enabled) {
    auto* sc = AsComponent<Afire::SkyComponent>(sky, Afire::ComponentKind::Sky);
    if (sc != nullptr) {
        sc->SetSkyEnabled(enabled != 0);
    }
}

void afire_text_overlay_set_text(AfireGameComponent* text, const char* utf8) {
    auto* to = AsComponent<Afire::TextOverlayComponent>(text, Afire::ComponentKind::TextOverlay);
    if (to == nullptr) {
        return;
    }
    to->SetText(utf8 != nullptr ? Afire::Utf8String(utf8) : Afire::Utf8String());
}

void afire_text_overlay_set_screen_position(AfireGameComponent* text, const float x, const float y) {
    auto* to = AsComponent<Afire::TextOverlayComponent>(text, Afire::ComponentKind::TextOverlay);
    if (to != nullptr) {
        to->SetScreenPosition(x, y);
    }
}

void afire_text_overlay_set_font_size_pixels(AfireGameComponent* text, const float px) {
    auto* to = AsComponent<Afire::TextOverlayComponent>(text, Afire::ComponentKind::TextOverlay);
    if (to != nullptr) {
        to->SetFontSizePixels(px);
    }
}

void afire_text_overlay_set_color(AfireGameComponent* text, const AfireVector3* rgb) {
    auto* to = AsComponent<Afire::TextOverlayComponent>(text, Afire::ComponentKind::TextOverlay);
    if (to == nullptr || rgb == nullptr) {
        return;
    }
    to->SetColor(ToVector3(*rgb));
}

void afire_text_overlay_set_alpha(AfireGameComponent* text, const float alpha) {
    auto* to = AsComponent<Afire::TextOverlayComponent>(text, Afire::ComponentKind::TextOverlay);
    if (to != nullptr) {
        to->SetAlpha(alpha);
    }
}

void afire_text_overlay_set_visible(AfireGameComponent* text, const int visible) {
    auto* to = AsComponent<Afire::TextOverlayComponent>(text, Afire::ComponentKind::TextOverlay);
    if (to != nullptr) {
        to->SetVisible(visible != 0);
    }
}

void afire_ui_canvas_set_enabled(AfireGameComponent* canvas, const int enabled) {
    auto* ui = AsComponent<Afire::UiCanvasComponent>(canvas, Afire::ComponentKind::UiCanvas);
    if (ui != nullptr) {
        ui->SetCanvasEnabled(enabled != 0);
    }
}

void afire_ui_canvas_set_sort_order(AfireGameComponent* canvas, const int sortOrder) {
    auto* ui = AsComponent<Afire::UiCanvasComponent>(canvas, Afire::ComponentKind::UiCanvas);
    if (ui != nullptr) {
        ui->SetSortOrder(sortOrder);
    }
}

void afire_ui_canvas_clear_root(AfireGameComponent* canvas) {
    auto* ui = AsComponent<Afire::UiCanvasComponent>(canvas, Afire::ComponentKind::UiCanvas);
    if (ui != nullptr) {
        Afire::UniquePtr<Afire::Ui::UiElementBase> empty{};
        ui->SetRoot(Afire::MoveTemp(empty));
    }
}

void afire_rigidbody_2d_get_velocity(const AfireGameComponent* body, AfireVector2* out) {
    const auto* rb = AsComponent<const Afire::Rigidbody2DComponent>(body, Afire::ComponentKind::Rigidbody2D);
    if (rb == nullptr || out == nullptr) {
        return;
    }
    *out = FromVector2(rb->GetVelocity());
}

void afire_rigidbody_2d_set_velocity(AfireGameComponent* body, const AfireVector2* v) {
    auto* rb = AsComponent<Afire::Rigidbody2DComponent>(body, Afire::ComponentKind::Rigidbody2D);
    if (rb == nullptr || v == nullptr) {
        return;
    }
    rb->SetVelocity(ToVector2(*v));
}

int afire_rigidbody_2d_is_grounded(const AfireGameComponent* body) {
    const auto* rb = AsComponent<const Afire::Rigidbody2DComponent>(body, Afire::ComponentKind::Rigidbody2D);
    return (rb != nullptr && rb->IsGrounded()) ? 1 : 0;
}

void afire_rigidbody_3d_get_velocity(const AfireGameComponent* body, AfireVector3* out) {
    const auto* rb = AsComponent<const Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb == nullptr || out == nullptr) {
        return;
    }
    *out = FromVector3(rb->GetVelocity());
}

void afire_rigidbody_3d_set_velocity(AfireGameComponent* body, const AfireVector3* v) {
    auto* rb = AsComponent<Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb == nullptr || v == nullptr) {
        return;
    }
    rb->SetVelocity(ToVector3(*v));
}

void afire_rigidbody_3d_get_angular_velocity(const AfireGameComponent* body, AfireVector3* out) {
    const auto* rb = AsComponent<const Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb == nullptr || out == nullptr) {
        return;
    }
    *out = FromVector3(rb->GetAngularVelocity());
}

void afire_rigidbody_3d_set_angular_velocity(AfireGameComponent* body, const AfireVector3* v) {
    auto* rb = AsComponent<Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb == nullptr || v == nullptr) {
        return;
    }
    rb->SetAngularVelocity(ToVector3(*v));
}

void afire_rigidbody_3d_set_linear_damping(AfireGameComponent* body, const float v) {
    auto* rb = AsComponent<Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb != nullptr) {
        rb->SetLinearDamping(v);
    }
}

void afire_rigidbody_3d_set_angular_damping(AfireGameComponent* body, const float v) {
    auto* rb = AsComponent<Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb != nullptr) {
        rb->SetAngularDamping(v);
    }
}

void afire_rigidbody_3d_set_restitution(AfireGameComponent* body, const float v) {
    auto* rb = AsComponent<Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb != nullptr) {
        rb->SetRestitution(v);
    }
}

void afire_rigidbody_3d_set_inverse_mass(AfireGameComponent* body, const float inverseMass) {
    auto* rb = AsComponent<Afire::Rigidbody3DComponent>(body, Afire::ComponentKind::Rigidbody3D);
    if (rb != nullptr) {
        rb->SetInverseMass(inverseMass);
    }
}

void afire_box_collider_2d_set_is_trigger(AfireGameComponent* collider, const int isTrigger) {
    auto* box = AsComponent<Afire::BoxCollider2DComponent>(collider, Afire::ComponentKind::BoxCollider2D);
    if (box != nullptr) {
        box->SetIsTrigger(isTrigger != 0);
    }
}

void afire_box_collider_2d_set_half_extents(AfireGameComponent* collider, const AfireVector2* halfExtents) {
    auto* box = AsComponent<Afire::BoxCollider2DComponent>(collider, Afire::ComponentKind::BoxCollider2D);
    if (box == nullptr || halfExtents == nullptr) {
        return;
    }
    box->SetHalfExtents(ToVector2(*halfExtents));
}

void afire_box_collider_2d_set_category_bits(AfireGameComponent* collider, const uint16_t bits) {
    auto* box = AsComponent<Afire::BoxCollider2DComponent>(collider, Afire::ComponentKind::BoxCollider2D);
    if (box != nullptr) {
        box->SetCategoryBits(bits);
    }
}

void afire_box_collider_2d_set_mask_bits(AfireGameComponent* collider, const uint16_t bits) {
    auto* box = AsComponent<Afire::BoxCollider2DComponent>(collider, Afire::ComponentKind::BoxCollider2D);
    if (box != nullptr) {
        box->SetMaskBits(bits);
    }
}

void afire_circle_collider_2d_set_is_trigger(AfireGameComponent* collider, const int isTrigger) {
    auto* circle = AsComponent<Afire::CircleCollider2DComponent>(collider, Afire::ComponentKind::CircleCollider2D);
    if (circle != nullptr) {
        circle->SetIsTrigger(isTrigger != 0);
    }
}

void afire_circle_collider_2d_set_radius(AfireGameComponent* collider, const float radius) {
    auto* circle = AsComponent<Afire::CircleCollider2DComponent>(collider, Afire::ComponentKind::CircleCollider2D);
    if (circle != nullptr) {
        circle->SetRadius(radius);
    }
}

void afire_circle_collider_2d_set_category_bits(AfireGameComponent* collider, const uint16_t bits) {
    auto* circle = AsComponent<Afire::CircleCollider2DComponent>(collider, Afire::ComponentKind::CircleCollider2D);
    if (circle != nullptr) {
        circle->SetCategoryBits(bits);
    }
}

void afire_circle_collider_2d_set_mask_bits(AfireGameComponent* collider, const uint16_t bits) {
    auto* circle = AsComponent<Afire::CircleCollider2DComponent>(collider, Afire::ComponentKind::CircleCollider2D);
    if (circle != nullptr) {
        circle->SetMaskBits(bits);
    }
}

std::uint32_t afire_animator_get_clip_index(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetClipIndex() : 0;
}

float afire_animator_get_time_seconds(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetTimeSeconds() : 0.0F;
}

float afire_animator_get_speed(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetSpeed() : 0.0F;
}

void afire_animator_set_clip_index(AfireGameComponent* animator, const std::uint32_t clipIndex) {
    auto* anim = AsComponent<Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim != nullptr) {
        anim->SetClipIndex(clipIndex);
    }
}

void afire_animator_set_speed(AfireGameComponent* animator, const float speed) {
    auto* anim = AsComponent<Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim != nullptr) {
        anim->SetSpeed(speed);
    }
}

void afire_animator_set_time_seconds(AfireGameComponent* animator, const float timeSeconds) {
    auto* anim = AsComponent<Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim != nullptr) {
        anim->SetTimeSeconds(timeSeconds);
    }
}

std::uint32_t afire_animator_get_clip_count(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetClipCount() : 0;
}

std::uint32_t afire_animator_get_loop_mode(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? static_cast<std::uint32_t>(anim->GetLoopMode()) : 0;
}

void afire_animator_set_loop_mode(AfireGameComponent* animator, const std::uint32_t loopMode) {
    auto* anim = AsComponent<Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim != nullptr) {
        anim->SetLoopMode(static_cast<Afire::AnimLoopMode>(loopMode));
    }
}

int afire_animator_is_clip_finished(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return (anim != nullptr && anim->IsClipFinished()) ? 1 : 0;
}

void afire_animator_set_clip_index_with_crossfade(
        AfireGameComponent* animator,
        const std::uint32_t clipIndex,
        const float crossfadeDurationSec) {
    auto* anim = AsComponent<Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim != nullptr) {
        anim->SetClipIndexWithCrossfade(clipIndex, crossfadeDurationSec);
    }
}

void afire_animator_set_locomotion_blend(
        AfireGameComponent* animator,
        const std::uint32_t clipA,
        const std::uint32_t clipB,
        const float blend01) {
    auto* anim = AsComponent<Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim != nullptr) {
        anim->SetLocomotionBlend(clipA, clipB, blend01);
    }
}

void afire_animator_clear_locomotion_blend(AfireGameComponent* animator) {
    auto* anim = AsComponent<Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim != nullptr) {
        anim->ClearLocomotionBlend();
    }
}

int afire_animator_is_locomotion_blending(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return (anim != nullptr && anim->IsLocomotionBlending()) ? 1 : 0;
}

float afire_animator_get_locomotion_blend01(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetLocomotionBlend01() : 0.0F;
}

std::uint32_t afire_animator_get_locomotion_blend_clip_a(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetLocomotionBlendClipA() : 0U;
}

std::uint32_t afire_animator_get_locomotion_blend_clip_b(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetLocomotionBlendClipB() : 0U;
}

int afire_animator_is_crossfading(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return (anim != nullptr && anim->IsCrossfading()) ? 1 : 0;
}

float afire_animator_get_crossfade_blend01(const AfireGameComponent* animator) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->GetCrossfadeBlend01() : 1.0F;
}

std::int32_t afire_animator_find_clip_index_by_name(const AfireGameComponent* animator, const char* name) {
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    return anim != nullptr ? anim->FindClipIndexByName(name) : -1;
}

int afire_animator_get_clip_name(
        const AfireGameComponent* animator,
        const std::uint32_t clipIndex,
        char* outUtf8,
        const std::uint32_t outCapacity) {
    if (outUtf8 == nullptr || outCapacity == 0) {
        return 0;
    }
    outUtf8[0] = '\0';
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (anim == nullptr) {
        return 0;
    }
    const Afire::Utf8String& name = anim->GetClipName(clipIndex);
    const char* src = name.CStr();
    if (src == nullptr) {
        return 0;
    }
    std::uint32_t i = 0;
    for (; src[i] != '\0' && i + 1 < outCapacity; ++i) {
        outUtf8[i] = src[i];
    }
    outUtf8[i] = '\0';
    return static_cast<int>(i);
}

void afire_sprite_animator_set_uniform_grid(
        AfireGameComponent* animator,
        const uint32_t columns,
        const uint32_t rows) {
    auto* sa = AsComponent<Afire::SpriteAnimatorComponent>(animator, Afire::ComponentKind::SpriteAnimator);
    if (sa != nullptr) {
        sa->SetUniformGrid(columns, rows);
    }
}

void afire_sprite_animator_clear_clips(AfireGameComponent* animator) {
    auto* sa = AsComponent<Afire::SpriteAnimatorComponent>(animator, Afire::ComponentKind::SpriteAnimator);
    if (sa != nullptr) {
        sa->ClearClips();
    }
}

void afire_sprite_animator_add_clip(AfireGameComponent* animator, const AfireSpriteAnimationClip* clip) {
    auto* sa = AsComponent<Afire::SpriteAnimatorComponent>(animator, Afire::ComponentKind::SpriteAnimator);
    if (sa == nullptr || clip == nullptr) {
        return;
    }
    Afire::SpriteAnimationClip cpp{
            .firstFrame = clip->firstFrame,
            .frameCount = clip->frameCount,
            .framesPerSecond = clip->framesPerSecond,
            .loop = clip->loop != 0,
    };
    sa->AddClip(cpp);
}

void afire_sprite_animator_set_clip_index(AfireGameComponent* animator, const uint32_t clipIndex) {
    auto* sa = AsComponent<Afire::SpriteAnimatorComponent>(animator, Afire::ComponentKind::SpriteAnimator);
    if (sa != nullptr) {
        sa->SetClipIndex(clipIndex);
    }
}

uint32_t afire_sprite_animator_get_clip_index(const AfireGameComponent* animator) {
    const auto* sa =
            AsComponent<const Afire::SpriteAnimatorComponent>(animator, Afire::ComponentKind::SpriteAnimator);
    return sa != nullptr ? sa->GetClipIndex() : 0U;
}

uint32_t afire_sprite_animator_get_clip_count(const AfireGameComponent* animator) {
    const auto* sa =
            AsComponent<const Afire::SpriteAnimatorComponent>(animator, Afire::ComponentKind::SpriteAnimator);
    return sa != nullptr ? sa->GetClipCount() : 0U;
}

int afire_sprite_animator_is_current_clip_finished(const AfireGameComponent* animator) {
    const auto* sa =
            AsComponent<const Afire::SpriteAnimatorComponent>(animator, Afire::ComponentKind::SpriteAnimator);
    return (sa != nullptr && sa->IsCurrentClipFinished()) ? 1 : 0;
}

void afire_sprite_animator_compute_uniform_grid_uv(
        const uint32_t columns,
        const uint32_t rows,
        const uint32_t linearFrame,
        AfireVector4* outUvRect) {
    if (outUvRect == nullptr) {
        return;
    }
    *outUvRect = FromVector4(Afire::SpriteAnimatorComponent::ComputeUniformGridUv(columns, rows, linearFrame));
}

void afire_sprite_2d_fsm_set_locomotion_clips(
        AfireGameComponent* fsm,
        const uint32_t idleClipIndex,
        const uint32_t moveClipIndex) {
    auto* driver = AsComponent<Afire::Sprite2DCharacterAnimFsmComponent>(
            fsm, Afire::ComponentKind::Sprite2DCharacterAnimFsm);
    if (driver != nullptr) {
        driver->SetLocomotionClips(idleClipIndex, moveClipIndex);
    }
}

void afire_sprite_2d_fsm_set_combat_clips(
        AfireGameComponent* fsm,
        const uint32_t attackClipIndex,
        const uint32_t hurtClipIndex) {
    auto* driver = AsComponent<Afire::Sprite2DCharacterAnimFsmComponent>(
            fsm, Afire::ComponentKind::Sprite2DCharacterAnimFsm);
    if (driver != nullptr) {
        driver->SetCombatClips(attackClipIndex, hurtClipIndex);
    }
}

void afire_sprite_2d_fsm_set_move_speed_threshold(AfireGameComponent* fsm, const float worldUnits) {
    auto* driver = AsComponent<Afire::Sprite2DCharacterAnimFsmComponent>(
            fsm, Afire::ComponentKind::Sprite2DCharacterAnimFsm);
    if (driver != nullptr) {
        driver->SetMoveSpeedThreshold(worldUnits);
    }
}

void afire_sprite_2d_fsm_set_locomotion_source(
        AfireGameComponent* fsm,
        const AfireSprite2DAnimLocomotionSource source) {
    auto* driver = AsComponent<Afire::Sprite2DCharacterAnimFsmComponent>(
            fsm, Afire::ComponentKind::Sprite2DCharacterAnimFsm);
    if (driver != nullptr) {
        driver->SetLocomotionSource(static_cast<Afire::Sprite2DAnimLocomotionSource>(source));
    }
}

void afire_sprite_2d_fsm_request_hurt(AfireGameComponent* fsm) {
    auto* driver = AsComponent<Afire::Sprite2DCharacterAnimFsmComponent>(
            fsm, Afire::ComponentKind::Sprite2DCharacterAnimFsm);
    if (driver != nullptr) {
        driver->RequestHurt();
    }
}

void afire_sprite_2d_fsm_request_attack(AfireGameComponent* fsm) {
    auto* driver = AsComponent<Afire::Sprite2DCharacterAnimFsmComponent>(
            fsm, Afire::ComponentKind::Sprite2DCharacterAnimFsm);
    if (driver != nullptr) {
        driver->RequestAttack();
    }
}

void afire_char_3d_fsm_set_locomotion_clips(
        AfireGameComponent* fsm,
        const std::uint32_t idleClipIndex,
        const std::uint32_t walkClipIndex,
        const std::uint32_t runClipIndex) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetLocomotionClips(idleClipIndex, walkClipIndex, runClipIndex);
    }
}

void afire_char_3d_fsm_configure_locomotion_from_skeleton(
        AfireGameComponent* fsm,
        const AfireGameComponent* animator,
        const std::uint32_t walkClipFallback) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (driver == nullptr || anim == nullptr || !anim->GetSkeleton()) {
        return;
    }
    driver->ConfigureLocomotionFromSkeleton(*anim->GetSkeleton(), walkClipFallback);
}

void afire_char_3d_fsm_set_attack_clip(AfireGameComponent* fsm, const std::uint32_t attackClipIndex) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetAttackClip(attackClipIndex);
    }
}

void afire_char_3d_fsm_set_combat_clips(
        AfireGameComponent* fsm,
        const std::uint32_t attackClipIndex,
        const std::uint32_t hurtClipIndex,
        const std::uint32_t staggerClipIndex,
        const std::uint32_t deathClipIndex) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetCombatClips(attackClipIndex, hurtClipIndex, staggerClipIndex, deathClipIndex);
    }
}

void afire_char_3d_fsm_set_hurt_clip(AfireGameComponent* fsm, const std::uint32_t hurtClipIndex) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetHurtClip(hurtClipIndex);
    }
}

void afire_char_3d_fsm_set_stagger_clip(AfireGameComponent* fsm, const std::uint32_t staggerClipIndex) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetStaggerClip(staggerClipIndex);
    }
}

void afire_char_3d_fsm_set_death_clip(AfireGameComponent* fsm, const std::uint32_t deathClipIndex) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetDeathClip(deathClipIndex);
    }
}

void afire_char_3d_fsm_set_walk_speed_threshold(AfireGameComponent* fsm, const float metersPerSecond) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetWalkSpeedThreshold(metersPerSecond);
    }
}

void afire_char_3d_fsm_set_run_speed_threshold(AfireGameComponent* fsm, const float metersPerSecond) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetRunSpeedThreshold(metersPerSecond);
    }
}

void afire_char_3d_fsm_set_crossfade_duration(AfireGameComponent* fsm, const float seconds) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetCrossfadeDuration(seconds);
    }
}

void afire_char_3d_fsm_set_locomotion_driving_enabled(AfireGameComponent* fsm, const int enabled) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetLocomotionDrivingEnabled(enabled != 0);
    }
}

void afire_char_3d_fsm_set_locomotion_input(
        AfireGameComponent* fsm,
        const int moving,
        const int sprint) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetLocomotionInput(moving != 0, sprint != 0);
    }
}

void afire_char_3d_fsm_set_manual_clip(
        AfireGameComponent* fsm,
        const std::uint32_t clipIndex,
        const std::uint32_t loopMode) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetManualClip(clipIndex, static_cast<Afire::AnimLoopMode>(loopMode));
    }
}

void afire_char_3d_fsm_clear_manual_clip(AfireGameComponent* fsm) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->ClearManualClip();
    }
}

void afire_char_3d_fsm_set_locomotion_blend_enabled(AfireGameComponent* fsm, const int enabled) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetLocomotionBlendEnabled(enabled != 0);
    }
}

void afire_char_3d_fsm_set_combat_blackboard_int_slot(AfireGameComponent* fsm, const std::size_t slotOrMax) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetCombatBlackboardIntSlot(slotOrMax);
    }
}

void afire_char_3d_fsm_request_hurt(AfireGameComponent* fsm) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->RequestHurt();
    }
}

void afire_char_3d_fsm_request_attack(AfireGameComponent* fsm) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->RequestAttack();
    }
}

void afire_char_3d_fsm_request_stagger(AfireGameComponent* fsm) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->RequestStagger();
    }
}

void afire_char_3d_fsm_request_death(AfireGameComponent* fsm) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->RequestDeath();
    }
}

int afire_char_3d_fsm_is_dead(const AfireGameComponent* fsm) {
    const auto* driver = AsComponent<const Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    return (driver != nullptr && driver->IsDead()) ? 1 : 0;
}

void afire_char_3d_fsm_set_locomotion_analog_speed(AfireGameComponent* fsm, const float speedMetersPerSecond) {
    auto* driver = AsComponent<Afire::Character3DAnimFsmComponent>(
            fsm, Afire::ComponentKind::Character3DAnimFsm);
    if (driver != nullptr) {
        driver->SetLocomotionAnalogSpeed(speedMetersPerSecond);
    }
}

AfireGameComponent* afire_object_add_animation_event_receiver(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::AnimationEventReceiverComponent>());
}

void afire_anim_event_receiver_clear_markers(AfireGameComponent* receiver) {
    auto* recv = AsComponent<Afire::AnimationEventReceiverComponent>(
            receiver, Afire::ComponentKind::AnimationEventReceiver);
    if (recv != nullptr) {
        recv->ClearMarkers();
    }
}

void afire_anim_event_receiver_import_from_skeleton(
        AfireGameComponent* receiver,
        const AfireGameComponent* animator) {
    auto* recv = AsComponent<Afire::AnimationEventReceiverComponent>(
            receiver, Afire::ComponentKind::AnimationEventReceiver);
    const auto* anim = AsComponent<const Afire::AnimatorComponent>(animator, Afire::ComponentKind::Animator);
    if (recv == nullptr || anim == nullptr || !anim->GetSkeleton()) {
        return;
    }
    recv->ImportFromSkeleton(*anim->GetSkeleton());
}

void afire_anim_event_receiver_set_callback(
        AfireGameComponent* receiver,
        const AfireAnimationEventCallbackFn callback,
        void* userData) {
    auto* recv = AsComponent<Afire::AnimationEventReceiverComponent>(
            receiver, Afire::ComponentKind::AnimationEventReceiver);
    if (recv != nullptr) {
        recv->SetScriptCallback(
                reinterpret_cast<Afire::AnimationEventScriptCallback>(callback),
                userData);
    }
}

AfireGameComponent* afire_object_add_attachment_socket(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::AttachmentSocketComponent>());
}

void afire_attachment_socket_set_source_object(
        AfireGameComponent* socket,
        AfireGameObject* sourceObject) {
    auto* attach = AsComponent<Afire::AttachmentSocketComponent>(
            socket, Afire::ComponentKind::AttachmentSocket);
    if (attach != nullptr) {
        attach->SetSourceObject(ToObject(sourceObject));
    }
}

void afire_attachment_socket_set_attached_object(
        AfireGameComponent* socket,
        AfireGameObject* attachedObject) {
    auto* attach = AsComponent<Afire::AttachmentSocketComponent>(
            socket, Afire::ComponentKind::AttachmentSocket);
    if (attach != nullptr) {
        attach->SetAttachedObject(ToObject(attachedObject));
    }
}

void afire_attachment_socket_set_joint_index(AfireGameComponent* socket, const std::uint32_t jointIndex) {
    auto* attach = AsComponent<Afire::AttachmentSocketComponent>(
            socket, Afire::ComponentKind::AttachmentSocket);
    if (attach != nullptr) {
        attach->SetJointIndex(jointIndex);
    }
}

int afire_attachment_socket_set_joint_by_name_pattern(AfireGameComponent* socket, const char* substring) {
    auto* attach = AsComponent<Afire::AttachmentSocketComponent>(
            socket, Afire::ComponentKind::AttachmentSocket);
    if (attach == nullptr) {
        return 0;
    }
    return attach->SetJointByNamePattern(substring) ? 1 : 0;
}

void afire_attachment_socket_set_local_offset(
        AfireGameComponent* socket,
        const AfireVector3* offset) {
    auto* attach = AsComponent<Afire::AttachmentSocketComponent>(
            socket, Afire::ComponentKind::AttachmentSocket);
    if (attach != nullptr && offset != nullptr) {
        attach->SetLocalOffset(ToVector3(*offset));
    }
}

void afire_attachment_socket_set_enabled(AfireGameComponent* socket, const int enabled) {
    auto* attach = AsComponent<Afire::AttachmentSocketComponent>(
            socket, Afire::ComponentKind::AttachmentSocket);
    if (attach != nullptr) {
        attach->SetEnabled(enabled != 0);
    }
}

void afire_particle_emitter_set_enabled(AfireGameComponent* emitter, const int enabled) {
    auto* pe = AsComponent<Afire::ParticleEmitterComponent>(emitter, Afire::ComponentKind::ParticleEmitter);
    if (pe != nullptr) {
        pe->SetEmitterEnabled(enabled != 0);
    }
}

void afire_particle_emitter_set_rate(AfireGameComponent* emitter, const float particlesPerSecond) {
    auto* pe = AsComponent<Afire::ParticleEmitterComponent>(emitter, Afire::ComponentKind::ParticleEmitter);
    if (pe != nullptr) {
        pe->SetEmissionRate(particlesPerSecond);
    }
}

void afire_particle_emitter_set_max_particles(AfireGameComponent* emitter, const int maxParticles) {
    auto* pe = AsComponent<Afire::ParticleEmitterComponent>(emitter, Afire::ComponentKind::ParticleEmitter);
    if (pe != nullptr && maxParticles >= 0) {
        pe->SetMaxParticles(static_cast<std::uint32_t>(maxParticles));
    }
}

void afire_vfx_player_set_asset_key(AfireGameComponent* player, const char* assetKey) {
    auto* vfx = AsComponent<Afire::VfxPlayerComponent>(player, Afire::ComponentKind::VfxPlayer);
    if (vfx != nullptr) {
        vfx->SetVfxAssetKey(assetKey);
    }
}

void afire_vfx_player_play(AfireGameObject* object, AfireGameComponent* player) {
    auto* go = ToObject(object);
    auto* vfx = AsComponent<Afire::VfxPlayerComponent>(player, Afire::ComponentKind::VfxPlayer);
    if (go != nullptr && vfx != nullptr) {
        vfx->Play(*go);
    }
}

void afire_vfx_player_play_once(AfireGameObject* object, AfireGameComponent* player) {
    auto* go = ToObject(object);
    auto* vfx = AsComponent<Afire::VfxPlayerComponent>(player, Afire::ComponentKind::VfxPlayer);
    if (go != nullptr && vfx != nullptr) {
        vfx->PlayOnce(*go);
    }
}

void afire_vfx_player_stop(AfireGameObject* object, AfireGameComponent* player) {
    auto* go = ToObject(object);
    auto* vfx = AsComponent<Afire::VfxPlayerComponent>(player, Afire::ComponentKind::VfxPlayer);
    if (go != nullptr && vfx != nullptr) {
        vfx->Stop(*go);
    }
}

AfireGameComponent* afire_object_add_terrain(
        AfireGameObject* object,
        const int subdivX,
        const int subdivZ,
        const float halfExtentX,
        const float halfExtentZ,
        const float heightScale,
        const AfireVector3* meshAlbedoRgb) {
    if (object == nullptr || meshAlbedoRgb == nullptr) {
        return nullptr;
    }
    Afire::TerrainGeneratorSettings settings{};
    settings.subdivX = subdivX;
    settings.subdivZ = subdivZ;
    settings.halfExtentX = halfExtentX;
    settings.halfExtentZ = halfExtentZ;
    settings.heightScale = heightScale;
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::TerrainComponent>(
            settings, ToVector3(*meshAlbedoRgb)));
}

AfireGameComponent* afire_object_add_directional_light(
        AfireGameObject* object,
        const AfireVector3* colorRgb,
        const float intensity) {
    if (object == nullptr || colorRgb == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::DirectionalLightComponent>(
            ToVector3(*colorRgb), intensity));
}

AfireGameComponent* afire_object_add_sound_cue(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(ToObject(object)->AddComponent<Afire::SoundCueComponent>());
}

}  // extern "C"

#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/foliage/FoliageInstancedMeshComponent.hpp"
#include "afire/ecs/components/foliage/GrassFieldComponent.hpp"
#include "afire/ecs/components/foliage/WindEnvironmentComponent.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace {

Afire::GameObject* ToObject(AfireGameObject* object) {
    return reinterpret_cast<Afire::GameObject*>(object);
}

Afire::GameWorld* ToWorld(AfireGameWorld* world) {
    return reinterpret_cast<Afire::GameWorld*>(world);
}

Afire::FoliageInstancedMeshComponent* AsFoliageInstanced(AfireGameComponent* component) {
    return Afire::Scripting::AsComponent<Afire::FoliageInstancedMeshComponent>(
            component, Afire::ComponentKind::FoliageInstancedMesh);
}

const Afire::FoliageInstancedMeshComponent* AsFoliageInstanced(const AfireGameComponent* component) {
    return Afire::Scripting::AsComponent<const Afire::FoliageInstancedMeshComponent>(
            component, Afire::ComponentKind::FoliageInstancedMesh);
}

Afire::GrassFieldComponent* AsGrassField(AfireGameComponent* component) {
    return Afire::Scripting::AsComponent<Afire::GrassFieldComponent>(
            component, Afire::ComponentKind::GrassField);
}

const Afire::GrassFieldComponent* AsGrassField(const AfireGameComponent* component) {
    return Afire::Scripting::AsComponent<const Afire::GrassFieldComponent>(
            component, Afire::ComponentKind::GrassField);
}

int SetMeshKey(
        Afire::FoliageInstancedMeshComponent& foliage,
        Afire::GameWorld& world,
        const char* meshKeyOrPath) {
    if (meshKeyOrPath == nullptr) {
        return 0;
    }
    Afire::SharedPtr<Afire::Mesh> mesh = world.Assets().TryGetMeshByKeyOrPath(meshKeyOrPath);
    if (!mesh) {
        return 0;
    }
    foliage.SetBladeMesh(mesh);
    return 1;
}

int SetTextureKey(
        Afire::FoliageInstancedMeshComponent& foliage,
        Afire::GameWorld& world,
        const char* textureKeyOrPath) {
    if (textureKeyOrPath == nullptr) {
        return 0;
    }
    Afire::SharedPtr<Afire::Texture2D> tex = world.Assets().TryGetTextureByKeyOrPath(textureKeyOrPath);
    if (!tex) {
        return 0;
    }
    foliage.SetAlbedoTexture(tex);
    return 1;
}

}  // namespace

extern "C" {

AfireGameComponent* afire_object_add_wind_environment(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::WindEnvironmentComponent>());
}

AfireGameComponent* afire_object_add_foliage_instanced_mesh(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::FoliageInstancedMeshComponent>());
}

void afire_foliage_instanced_set_enabled(AfireGameComponent* foliage, const int enabled) {
    auto* c = AsFoliageInstanced(foliage);
    if (c != nullptr) {
        c->SetEnabled(enabled != 0);
    }
}

int afire_foliage_instanced_get_enabled(const AfireGameComponent* foliage) {
    const auto* c = AsFoliageInstanced(foliage);
    return c != nullptr && c->IsEnabled() ? 1 : 0;
}

int afire_foliage_instanced_set_blade_mesh_key(
        AfireGameComponent* foliage,
        AfireGameWorld* world,
        const char* meshKeyOrPath) {
    if (foliage == nullptr || world == nullptr) {
        return 0;
    }
    auto* c = AsFoliageInstanced(foliage);
    return c != nullptr ? SetMeshKey(*c, *ToWorld(world), meshKeyOrPath) : 0;
}

int afire_foliage_instanced_set_albedo_texture_key(
        AfireGameComponent* foliage,
        AfireGameWorld* world,
        const char* textureKeyOrPath) {
    if (foliage == nullptr || world == nullptr) {
        return 0;
    }
    auto* c = AsFoliageInstanced(foliage);
    return c != nullptr ? SetTextureKey(*c, *ToWorld(world), textureKeyOrPath) : 0;
}

void afire_foliage_instanced_get_albedo_tint(const AfireGameComponent* foliage, AfireVector3* outRgb) {
    if (outRgb == nullptr) {
        return;
    }
    const auto* c = AsFoliageInstanced(foliage);
    *outRgb = c != nullptr ? Afire::Scripting::FromVector3(c->GetAlbedoTint())
                           : AfireVector3{0.5F, 0.9F, 0.4F};
}

void afire_foliage_instanced_set_albedo_tint(AfireGameComponent* foliage, const AfireVector3* rgb) {
    if (rgb == nullptr) {
        return;
    }
    auto* c = AsFoliageInstanced(foliage);
    if (c != nullptr) {
        c->SetAlbedoTint(Afire::Scripting::ToVector3(*rgb));
    }
}

float afire_foliage_instanced_get_alpha_cutoff(const AfireGameComponent* foliage) {
    const auto* c = AsFoliageInstanced(foliage);
    return c != nullptr ? c->GetAlphaCutoff() : 0.35F;
}

void afire_foliage_instanced_set_alpha_cutoff(AfireGameComponent* foliage, const float value) {
    auto* c = AsFoliageInstanced(foliage);
    if (c != nullptr) {
        c->SetAlphaCutoff(value);
    }
}

float afire_foliage_instanced_get_wind_bend_scale(const AfireGameComponent* foliage) {
    const auto* c = AsFoliageInstanced(foliage);
    return c != nullptr ? c->GetWindBendScale() : 0.28F;
}

void afire_foliage_instanced_set_wind_bend_scale(AfireGameComponent* foliage, const float scale) {
    auto* c = AsFoliageInstanced(foliage);
    if (c != nullptr) {
        c->SetWindBendScale(scale);
    }
}

void afire_foliage_instanced_configure_grid(
        AfireGameComponent* foliage,
        const int columns,
        const int rows,
        const float spacingMeters) {
    auto* c = AsFoliageInstanced(foliage);
    if (c != nullptr) {
        c->ConfigureGrid(columns, rows, spacingMeters);
    }
}

void afire_foliage_instanced_configure_grid_within_square(
        AfireGameComponent* foliage,
        const float halfExtentMeters,
        const float spacingMeters,
        const float edgeMarginMeters) {
    auto* c = AsFoliageInstanced(foliage);
    if (c != nullptr) {
        c->ConfigureGridWithinSquare(halfExtentMeters, spacingMeters, edgeMarginMeters);
    }
}

AfireGameComponent* afire_object_add_grass_field(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<AfireGameComponent*>(
            ToObject(object)->AddComponent<Afire::GrassFieldComponent>());
}

int afire_grass_field_set_blade_mesh_key(
        AfireGameComponent* grass,
        AfireGameWorld* world,
        const char* meshKeyOrPath) {
    if (grass == nullptr || world == nullptr) {
        return 0;
    }
    auto* c = AsGrassField(grass);
    if (c == nullptr) {
        return 0;
    }
    if (meshKeyOrPath == nullptr) {
        return 0;
    }
    Afire::SharedPtr<Afire::Mesh> mesh = ToWorld(world)->Assets().TryGetMeshByKeyOrPath(meshKeyOrPath);
    if (!mesh) {
        return 0;
    }
    c->SetBladeMesh(mesh);
    return 1;
}

int afire_grass_field_set_albedo_texture_key(
        AfireGameComponent* grass,
        AfireGameWorld* world,
        const char* textureKeyOrPath) {
    if (grass == nullptr || world == nullptr) {
        return 0;
    }
    auto* c = AsGrassField(grass);
    if (c == nullptr) {
        return 0;
    }
    if (textureKeyOrPath == nullptr) {
        return 0;
    }
    Afire::SharedPtr<Afire::Texture2D> tex = ToWorld(world)->Assets().TryGetTextureByKeyOrPath(textureKeyOrPath);
    if (!tex) {
        return 0;
    }
    c->SetAlbedoTexture(tex);
    return 1;
}

}  // extern "C"

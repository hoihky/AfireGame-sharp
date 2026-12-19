#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/ai/NavigationSubsystem.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/animation/AnimationHitbox2DComponent.hpp"
#include "afire/ecs/components/gameplay/DamageZone2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Projectile2DComponent.hpp"
#include "afire/math/Vector2.hpp"
#include "afire/physics/2d/PhysicsQueries2D.hpp"
#include "afire/scene/core/GameWorld.hpp"

/* Gameplay component thunks are generated in AfireInteropComponentBindings.generated.cpp */

namespace {

[[nodiscard]] Afire::PhysicsQueryFilter2D ToCppFilter(const AfirePhysicsQueryFilter2D& filter) noexcept {
    return {
            .queryCategoryBits = filter.queryCategoryBits,
            .queryMaskBits = filter.queryMaskBits,
            .hitSolids = filter.hitSolids != 0,
            .hitTriggers = filter.hitTriggers != 0,
    };
}

}  // namespace

extern "C" {

void afire_world_run_gameplay_slice(AfireGameWorld* world) {
    if (world == nullptr) {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->Simulation().RunGameplaySlice();
}

void afire_world_gameplay_after_physics_2d(AfireGameWorld* world) {
    if (world == nullptr) {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->Gameplay().AfterPhysics2D();
}

int afire_world_gameplay_interact_press(AfireGameWorld* world, AfireGameObject* instigator) {
    if (world == nullptr || instigator == nullptr) {
        return 0;
    }
    return reinterpret_cast<Afire::GameWorld*>(world)
                           ->Gameplay()
                           .InteractPress(*reinterpret_cast<Afire::GameObject*>(instigator))
                   ? 1
                   : 0;
}

void afire_world_gameplay_interact_if_pressed_2d(
        AfireGameWorld* world,
        AfireGameObject* instigator,
        const int pressed) {
    if (world == nullptr || instigator == nullptr) {
        return;
    }
    reinterpret_cast<Afire::GameWorld*>(world)->Gameplay().InteractIfPressed2D(
            *reinterpret_cast<Afire::GameObject*>(instigator),
            pressed != 0);
}

void afire_world_process_grid_nav_2d(AfireGameWorld* world, const float deltaTimeSeconds) {
    if (world == nullptr) {
        return;
    }
    Afire::NavSubsystem::ProcessGridNav2D(
            *reinterpret_cast<Afire::GameWorld*>(world),
            deltaTimeSeconds);
}

void afire_projectile2_d_activate(
        AfireGameComponent* projectile,
        const AfireVector2* worldPosition,
        const AfireVector2* velocity,
        AfireGameObject* instigator) {
    auto* self = Afire::Scripting::AsComponent<Afire::Projectile2DComponent>(
            projectile, Afire::ComponentKind::Projectile2D);
    if (self == nullptr || worldPosition == nullptr || velocity == nullptr) {
        return;
    }
    self->Activate(
            Afire::Vector2{worldPosition->x, worldPosition->y},
            Afire::Vector2{velocity->x, velocity->y},
            reinterpret_cast<Afire::GameObject*>(instigator));
}

void afire_projectile2_d_set_target_filter(
        AfireGameComponent* projectile,
        const AfirePhysicsQueryFilter2D* filter) {
    auto* self = Afire::Scripting::AsComponent<Afire::Projectile2DComponent>(
            projectile, Afire::ComponentKind::Projectile2D);
    if (self == nullptr || filter == nullptr) {
        return;
    }
    self->SetTargetFilter(ToCppFilter(*filter));
}

void afire_animation_hitbox2_d_set_query_filter(
        AfireGameComponent* hitbox,
        const AfirePhysicsQueryFilter2D* filter) {
    auto* self = Afire::Scripting::AsComponent<Afire::AnimationHitbox2DComponent>(
            hitbox, Afire::ComponentKind::AnimationHitbox2D);
    if (self == nullptr || filter == nullptr) {
        return;
    }
    self->SetQueryFilter(ToCppFilter(*filter));
}

void afire_damage_zone2_d_set_target_filter(
        AfireGameComponent* zone,
        const AfirePhysicsQueryFilter2D* filter) {
    auto* self = Afire::Scripting::AsComponent<Afire::DamageZone2DComponent>(
            zone, Afire::ComponentKind::DamageZone2D);
    if (self == nullptr || filter == nullptr) {
        return;
    }
    self->SetTargetFilter(ToCppFilter(*filter));
}

}  // extern "C"

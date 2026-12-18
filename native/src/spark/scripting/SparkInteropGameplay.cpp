#include "spark/scripting/SparkInterop.h"
#include "spark/scripting/SparkInteropInternal.hpp"

#include "spark/ai/NavigationSubsystem.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/animation/AnimationHitbox2DComponent.hpp"
#include "spark/ecs/components/gameplay/DamageZone2DComponent.hpp"
#include "spark/ecs/components/physics/2d/Projectile2DComponent.hpp"
#include "spark/math/Vector2.hpp"
#include "spark/physics/2d/PhysicsQueries2D.hpp"
#include "spark/scene/core/GameWorld.hpp"

/* Gameplay component thunks are generated in SparkInteropComponentBindings.generated.cpp */

namespace {

[[nodiscard]] Spark::PhysicsQueryFilter2D ToCppFilter(const SparkPhysicsQueryFilter2D& filter) noexcept {
    return {
            .queryCategoryBits = filter.queryCategoryBits,
            .queryMaskBits = filter.queryMaskBits,
            .hitSolids = filter.hitSolids != 0,
            .hitTriggers = filter.hitTriggers != 0,
    };
}

}  // namespace

extern "C" {

void spark_world_run_gameplay_slice(SparkGameWorld* world) {
    if (world == nullptr) {
        return;
    }
    reinterpret_cast<Spark::GameWorld*>(world)->Simulation().RunGameplaySlice();
}

void spark_world_gameplay_after_physics_2d(SparkGameWorld* world) {
    if (world == nullptr) {
        return;
    }
    reinterpret_cast<Spark::GameWorld*>(world)->Gameplay().AfterPhysics2D();
}

int spark_world_gameplay_interact_press(SparkGameWorld* world, SparkGameObject* instigator) {
    if (world == nullptr || instigator == nullptr) {
        return 0;
    }
    return reinterpret_cast<Spark::GameWorld*>(world)
                           ->Gameplay()
                           .InteractPress(*reinterpret_cast<Spark::GameObject*>(instigator))
                   ? 1
                   : 0;
}

void spark_world_gameplay_interact_if_pressed_2d(
        SparkGameWorld* world,
        SparkGameObject* instigator,
        const int pressed) {
    if (world == nullptr || instigator == nullptr) {
        return;
    }
    reinterpret_cast<Spark::GameWorld*>(world)->Gameplay().InteractIfPressed2D(
            *reinterpret_cast<Spark::GameObject*>(instigator),
            pressed != 0);
}

void spark_world_process_grid_nav_2d(SparkGameWorld* world, const float deltaTimeSeconds) {
    if (world == nullptr) {
        return;
    }
    Spark::NavSubsystem::ProcessGridNav2D(
            *reinterpret_cast<Spark::GameWorld*>(world),
            deltaTimeSeconds);
}

void spark_projectile2_d_activate(
        SparkGameComponent* projectile,
        const SparkVector2* worldPosition,
        const SparkVector2* velocity,
        SparkGameObject* instigator) {
    auto* self = Spark::Scripting::AsComponent<Spark::Projectile2DComponent>(
            projectile, Spark::ComponentKind::Projectile2D);
    if (self == nullptr || worldPosition == nullptr || velocity == nullptr) {
        return;
    }
    self->Activate(
            Spark::Vector2{worldPosition->x, worldPosition->y},
            Spark::Vector2{velocity->x, velocity->y},
            reinterpret_cast<Spark::GameObject*>(instigator));
}

void spark_projectile2_d_set_target_filter(
        SparkGameComponent* projectile,
        const SparkPhysicsQueryFilter2D* filter) {
    auto* self = Spark::Scripting::AsComponent<Spark::Projectile2DComponent>(
            projectile, Spark::ComponentKind::Projectile2D);
    if (self == nullptr || filter == nullptr) {
        return;
    }
    self->SetTargetFilter(ToCppFilter(*filter));
}

void spark_animation_hitbox2_d_set_query_filter(
        SparkGameComponent* hitbox,
        const SparkPhysicsQueryFilter2D* filter) {
    auto* self = Spark::Scripting::AsComponent<Spark::AnimationHitbox2DComponent>(
            hitbox, Spark::ComponentKind::AnimationHitbox2D);
    if (self == nullptr || filter == nullptr) {
        return;
    }
    self->SetQueryFilter(ToCppFilter(*filter));
}

void spark_damage_zone2_d_set_target_filter(
        SparkGameComponent* zone,
        const SparkPhysicsQueryFilter2D* filter) {
    auto* self = Spark::Scripting::AsComponent<Spark::DamageZone2DComponent>(
            zone, Spark::ComponentKind::DamageZone2D);
    if (self == nullptr || filter == nullptr) {
        return;
    }
    self->SetTargetFilter(ToCppFilter(*filter));
}

}  // extern "C"

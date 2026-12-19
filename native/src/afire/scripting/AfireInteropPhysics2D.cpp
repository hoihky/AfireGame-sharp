#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/physics/2d/CollisionFilter2D.hpp"
#include "afire/physics/2d/PhysicsQueries2D.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <algorithm>

using namespace Afire::Scripting;

namespace {

[[nodiscard]] Afire::PhysicsQueryFilter2D ToCppFilter(const AfirePhysicsQueryFilter2D& filter) noexcept {
    return {
            .queryCategoryBits = filter.queryCategoryBits,
            .queryMaskBits = filter.queryMaskBits,
            .hitSolids = filter.hitSolids != 0,
            .hitTriggers = filter.hitTriggers != 0,
    };
}

[[nodiscard]] std::uint32_t CopyHits(
        const Afire::Array<Afire::PhysicsQueryHit2D>& src,
        AfirePhysicsQueryHit2D* outHits,
        const std::uint32_t maxHits) noexcept {
    const std::uint32_t total = static_cast<std::uint32_t>(src.GetSize());
    if (outHits == nullptr || maxHits == 0U) {
        return total;
    }
    const std::uint32_t writeCount = (std::min)(total, maxHits);
    for (std::uint32_t i = 0; i < writeCount; ++i) {
        outHits[i].staticColliderIndex = src[i].staticColliderIndex;
        outHits[i].owner = reinterpret_cast<AfireGameObject*>(src[i].owner);
    }
    return total;
}

}  // namespace

extern "C" {

uint16_t afire_collision_filter_2d_layer_bit(const uint32_t layerIndex) {
    return Afire::CollisionFilter2D::LayerBit(layerIndex);
}

uint16_t afire_collision_filter_2d_all_layers_mask(void) {
    return Afire::CollisionFilter2D::AllLayersMask();
}

uint16_t afire_collision_filter_2d_default_category(void) {
    return Afire::CollisionFilter2D::DefaultCategory();
}

uint32_t afire_physics_query_overlap_circle_world_2d(
        AfireGameWorld* world,
        const float centerX,
        const float centerY,
        const float radius,
        const AfirePhysicsQueryFilter2D* filter,
        AfirePhysicsQueryHit2D* outHits,
        const uint32_t maxHits,
        const float cellWorldSize) {
    if (world == nullptr || filter == nullptr) {
        return 0U;
    }
    Afire::Array<Afire::PhysicsQueryHit2D> scratch;
    Afire::QueryOverlapCircleWorld2D(
            *reinterpret_cast<Afire::GameWorld*>(world),
            centerX,
            centerY,
            radius,
            ToCppFilter(*filter),
            scratch,
            cellWorldSize);
    return CopyHits(scratch, outHits, maxHits);
}

uint32_t afire_physics_query_overlap_arc_world_statics_2d(
        AfireGameWorld* world,
        const float originX,
        const float originY,
        const float radius,
        const float dirX,
        const float dirY,
        const float halfAngleRadians,
        const AfirePhysicsQueryFilter2D* filter,
        AfirePhysicsQueryHit2D* outHits,
        const uint32_t maxHits,
        const float cellWorldSize) {
    if (world == nullptr || filter == nullptr) {
        return 0U;
    }
    Afire::Array<Afire::PhysicsQueryHit2D> scratch;
    Afire::QueryOverlapArcWorldStatics2D(
            *reinterpret_cast<Afire::GameWorld*>(world),
            originX,
            originY,
            radius,
            dirX,
            dirY,
            halfAngleRadians,
            ToCppFilter(*filter),
            scratch,
            cellWorldSize);
    return CopyHits(scratch, outHits, maxHits);
}

}  // extern "C"

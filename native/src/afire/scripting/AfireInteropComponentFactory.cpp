#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/EcsGameplay.hpp"

#include "AfireInteropComponentFactory.generated.cpp"

namespace {

Afire::GameObject* ToObject(AfireGameObject* object) {
    return reinterpret_cast<Afire::GameObject*>(object);
}

}  // namespace

extern "C" {

AfireComponentKind afire_component_get_kind(const AfireGameComponent* component) {
    if (component == nullptr) {
        return AfireComponentKind_Unknown;
    }
    const auto* base = reinterpret_cast<const Afire::GameComponent*>(component);
    return static_cast<AfireComponentKind>(static_cast<std::uint32_t>(base->Kind()));
}

AfireGameComponent* afire_object_get_or_add_default_component(AfireGameObject* object, AfireComponentKind kind) {
    if (object == nullptr || kind == AfireComponentKind_Unknown) {
        return nullptr;
    }
    return AfireInteropFactory::DispatchGetOrAddDefault(ToObject(object), kind);
}

}  // extern "C"

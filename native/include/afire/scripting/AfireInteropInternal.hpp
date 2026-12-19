#pragma once

#include "afire/ecs/GameComponent.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector2.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/scripting/AfireInterop.h"

namespace Afire::Scripting {

[[nodiscard]] ComponentKind ToComponentKind(AfireComponentKind kind) noexcept;

template<typename T>
[[nodiscard]] T* AsComponent(AfireGameComponent* component, ComponentKind expected) noexcept {
    if (component == nullptr) {
        return nullptr;
    }
    auto* base = reinterpret_cast<GameComponent*>(component);
    if (base->Kind() != expected) {
        return nullptr;
    }
    return static_cast<T*>(base);
}

template<typename T>
[[nodiscard]] const T* AsComponent(const AfireGameComponent* component, ComponentKind expected) noexcept {
    return AsComponent<T>(const_cast<AfireGameComponent*>(component), expected);
}

[[nodiscard]] Vector3 ToVector3(AfireVector3 v) noexcept;
[[nodiscard]] AfireVector3 FromVector3(const Vector3& v) noexcept;
[[nodiscard]] Vector4 ToVector4(AfireVector4 v) noexcept;
[[nodiscard]] AfireVector4 FromVector4(const Vector4& v) noexcept;
[[nodiscard]] Vector2 ToVector2(AfireVector2 v) noexcept;
[[nodiscard]] AfireVector2 FromVector2(const Vector2& v) noexcept;
[[nodiscard]] Quaternion ToQuaternion(AfireQuaternion q) noexcept;
[[nodiscard]] AfireQuaternion FromQuaternion(const Quaternion& q) noexcept;
[[nodiscard]] Matrix4 ToMatrix4(const AfireMatrix4& m) noexcept;
[[nodiscard]] AfireMatrix4 FromMatrix4(const Matrix4& m) noexcept;

}  // namespace Afire::Scripting

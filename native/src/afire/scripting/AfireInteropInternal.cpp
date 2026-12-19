#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/math/Matrix4.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector2.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/math/Vector4.hpp"

namespace Afire::Scripting {

ComponentKind ToComponentKind(const AfireComponentKind kind) noexcept {
    return static_cast<ComponentKind>(static_cast<std::uint32_t>(kind));
}

Vector3 ToVector3(const AfireVector3 v) noexcept {
    return {v.x, v.y, v.z};
}

AfireVector3 FromVector3(const Vector3& v) noexcept {
    return {v.x, v.y, v.z};
}

Vector4 ToVector4(const AfireVector4 v) noexcept {
    return {v.x, v.y, v.z, v.w};
}

AfireVector4 FromVector4(const Vector4& v) noexcept {
    return {v.x, v.y, v.z, v.w};
}

Vector2 ToVector2(const AfireVector2 v) noexcept {
    return {v.x, v.y};
}

AfireVector2 FromVector2(const Vector2& v) noexcept {
    return {v.x, v.y};
}

Quaternion ToQuaternion(const AfireQuaternion q) noexcept {
    return {q.x, q.y, q.z, q.w};
}

AfireQuaternion FromQuaternion(const Quaternion& q) noexcept {
    return {q.x, q.y, q.z, q.w};
}

Matrix4 ToMatrix4(const AfireMatrix4& m) noexcept {
    Matrix4 out{};
    for (int i = 0; i < 16; ++i) {
        out.m[i] = m.m[i];
    }
    return out;
}

AfireMatrix4 FromMatrix4(const Matrix4& m) noexcept {
    AfireMatrix4 out{};
    for (int i = 0; i < 16; ++i) {
        out.m[i] = m.m[i];
    }
    return out;
}

}  // namespace Afire::Scripting

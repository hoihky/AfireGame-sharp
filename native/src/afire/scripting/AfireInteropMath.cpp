#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/math/Matrix4.hpp"
#include "afire/scene/camera/Camera2D.hpp"

#include <cmath>

#include <cstring>

using namespace Afire::Scripting;

extern "C" {

void afire_mat4_perspective_vulkan(
        AfireMatrix4* out,
        const float verticalFovYRad,
        const float aspect,
        const float nearZ,
        const float farZ) {
    if (out == nullptr) {
        return;
    }
    *out = FromMatrix4(Afire::Matrix4::PerspectiveVulkan(verticalFovYRad, aspect, nearZ, farZ));
}

void afire_mat4_orthographic_vulkan(
        AfireMatrix4* out,
        const float left,
        const float right,
        const float bottom,
        const float top,
        const float nearZ,
        const float farZ) {
    if (out == nullptr) {
        return;
    }
    *out = FromMatrix4(Afire::Matrix4::OrthographicVulkan(left, right, bottom, top, nearZ, farZ));
}

void afire_mat4_mul(AfireMatrix4* out, const AfireMatrix4* a, const AfireMatrix4* b) {
    if (out == nullptr || a == nullptr || b == nullptr) {
        return;
    }
    *out = FromMatrix4(ToMatrix4(*a) * ToMatrix4(*b));
}

int afire_mat4_try_invert(AfireMatrix4* out, const AfireMatrix4* m) {
    if (out == nullptr || m == nullptr) {
        return 0;
    }
    Afire::Matrix4 inverted{};
    if (!ToMatrix4(*m).TryInvert(inverted)) {
        return 0;
    }
    *out = FromMatrix4(inverted);
    return 1;
}

void afire_mat4_camera2d_view_projection(
        AfireMatrix4* out,
        const float orthoHalfHeight,
        const float aspect,
        const AfireVector3* cameraPositionWorld) {
    if (out == nullptr) {
        return;
    }
    Afire::Camera2D camera{};
    camera.halfExtentY = orthoHalfHeight;
    if (cameraPositionWorld != nullptr) {
        camera.position = ToVector3(*cameraPositionWorld);
    }
    const float framebufferHeight = orthoHalfHeight * 2.0F;
    const float framebufferWidth = framebufferHeight * aspect;
    *out = FromMatrix4(camera.ViewProjection(framebufferWidth, framebufferHeight));
}

void afire_camera2d_view_projection(
        const AfireCamera2D* camera,
        const float framebufferWidth,
        const float framebufferHeight,
        AfireMatrix4* out) {
    if (camera == nullptr || out == nullptr) {
        return;
    }
    Afire::Camera2D cpp{};
    cpp.position = ToVector3(camera->position);
    cpp.rotationRad = camera->rotationRad;
    cpp.halfExtentY = camera->halfExtentY;
    cpp.clipNearZ = camera->clipNearZ;
    cpp.clipFarZ = camera->clipFarZ;
    *out = FromMatrix4(cpp.ViewProjection(framebufferWidth, framebufferHeight));
}

void afire_camera2d_billboard_basis(
        const AfireCamera2D* camera,
        AfireVector3* outRight,
        AfireVector3* outUp) {
    if (camera == nullptr || outRight == nullptr || outUp == nullptr) {
        return;
    }
    Afire::Camera2D cpp{};
    cpp.position = ToVector3(camera->position);
    cpp.rotationRad = camera->rotationRad;
    cpp.halfExtentY = camera->halfExtentY;
    Afire::Vector3 right{};
    Afire::Vector3 up{};
    cpp.BillboardBasisWorld(right, up);
    *outRight = FromVector3(right);
    *outUp = FromVector3(up);
}

}  // extern "C"

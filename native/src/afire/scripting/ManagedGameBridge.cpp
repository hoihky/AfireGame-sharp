#include "afire/scripting/ManagedGameBridge.hpp"

namespace Afire {

void ManagedGameBridge::SetCallbacks(AfireManagedGameCallbacks value) {
    callbacks = value;
}

void ManagedGameBridge::OnAttach(IEngineContext& context) {
    if (callbacks.onAttach != nullptr) {
        callbacks.onAttach(
                callbacks.userData,
                reinterpret_cast<AfireEngineContext*>(&context));
    }
}

void ManagedGameBridge::OnDetach() {
    if (callbacks.onDetach != nullptr) {
        callbacks.onDetach(callbacks.userData);
    }
}

void ManagedGameBridge::OnUpdate(const FrameTiming& timing, IEngineContext& context) {
    if (callbacks.onUpdate != nullptr) {
        const AfireFrameTiming nativeTiming{
                .deltaTimeSeconds = timing.deltaTimeSeconds,
                .totalTimeSeconds = timing.totalTimeSeconds,
                .frameIndex = timing.frameIndex,
        };
        callbacks.onUpdate(
                callbacks.userData,
                &nativeTiming,
                reinterpret_cast<AfireEngineContext*>(&context));
    }
}

void ManagedGameBridge::OnRender(IRenderFrame& frame, IEngineContext& context) {
    if (callbacks.onRender != nullptr) {
        callbacks.onRender(
                callbacks.userData,
                reinterpret_cast<AfireRenderFrame*>(&frame),
                reinterpret_cast<AfireEngineContext*>(&context));
    }
}

}  // namespace Afire

#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/ecs/GameComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/Signal.hpp"
#include "afire/ecs/components/script/ScriptSignalListenerComponent.hpp"

extern "C" {

void afire_object_emit_signal(
        AfireGameObject* object,
        const AfireSignalId id,
        const AfireSignalPayload* payload,
        AfireGameComponent* sender) {
    if (object == nullptr) {
        return;
    }
    auto* obj = reinterpret_cast<Afire::GameObject*>(object);
    Afire::SignalPayload cppPayload{};
    if (payload != nullptr) {
        cppPayload.ptr = payload->ptr;
        cppPayload.a = payload->a;
        cppPayload.b = payload->b;
    }
    auto* cppSender = reinterpret_cast<Afire::GameComponent*>(sender);
    obj->EmitSignal(static_cast<Afire::SignalId>(static_cast<std::uint32_t>(id)), cppPayload, cppSender);
}

AfireGameComponent* afire_object_add_script_signal_listener(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    auto* obj = reinterpret_cast<Afire::GameObject*>(object);
    return reinterpret_cast<AfireGameComponent*>(obj->AddComponent<Afire::ScriptSignalListenerComponent>());
}

AfireGameComponent* afire_object_get_or_add_script_signal_listener(AfireGameObject* object) {
    if (object == nullptr) {
        return nullptr;
    }
    auto* obj = reinterpret_cast<Afire::GameObject*>(object);
    if (Afire::ScriptSignalListenerComponent* existing = obj->GetComponent<Afire::ScriptSignalListenerComponent>()) {
        return reinterpret_cast<AfireGameComponent*>(existing);
    }
    return afire_object_add_script_signal_listener(object);
}

void afire_script_signal_listener_set_listen_signal(
        AfireGameComponent* listener,
        const AfireSignalId id) {
    auto* self = Afire::Scripting::AsComponent<Afire::ScriptSignalListenerComponent>(
            listener,
            Afire::ComponentKind::ScriptSignalListener);
    if (self == nullptr) {
        return;
    }
    self->SetListenSignal(static_cast<Afire::SignalId>(static_cast<std::uint32_t>(id)));
}

AfireSignalId afire_script_signal_listener_get_listen_signal(const AfireGameComponent* listener) {
    const auto* self = Afire::Scripting::AsComponent<const Afire::ScriptSignalListenerComponent>(
            listener,
            Afire::ComponentKind::ScriptSignalListener);
    if (self == nullptr) {
        return AfireSignalId_None;
    }
    return static_cast<AfireSignalId>(static_cast<std::uint32_t>(self->GetListenSignal()));
}

void afire_script_signal_listener_set_callback(
        AfireGameComponent* listener,
        const AfireSignalScriptCallbackFn callback,
        void* userData) {
    auto* self = Afire::Scripting::AsComponent<Afire::ScriptSignalListenerComponent>(
            listener,
            Afire::ComponentKind::ScriptSignalListener);
    if (self == nullptr) {
        return;
    }
    self->SetScriptCallback(
            reinterpret_cast<Afire::ScriptSignalCallback>(callback),
            userData);
}

}  // extern "C"

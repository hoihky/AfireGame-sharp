#pragma once

#include "afire/engine/Game.hpp"
#include "afire/scripting/AfireInterop.h"

namespace Afire {

/** Forwards Game lifecycle to managed callbacks registered via AfireHostApi. */
class ManagedGameBridge final : public Game {
public:
    void SetCallbacks(AfireManagedGameCallbacks callbacks);

    void OnAttach(IEngineContext& context) override;
    void OnDetach() override;
    void OnUpdate(const FrameTiming& timing, IEngineContext& context) override;
    void OnRender(IRenderFrame& frame, IEngineContext& context) override;

private:
    AfireManagedGameCallbacks callbacks{};
};

}  // namespace Afire

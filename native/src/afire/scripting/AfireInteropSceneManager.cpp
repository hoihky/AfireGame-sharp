#include "afire/scripting/AfireInterop.h"
#include "afire/scripting/AfireInteropInternal.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/load/SceneManager.hpp"

#include <algorithm>
#include <new>

namespace {

struct AfireSceneManagerImpl {
    Afire::GameWorld* world = nullptr;
    Afire::SceneManager sceneMgr;

    explicit AfireSceneManagerImpl(Afire::GameWorld& inWorld) : world(&inWorld), sceneMgr(inWorld) {}
};

Afire::SceneLoadOptions ToSceneLoadOptions(const AfireSceneLoadOptions* options) {
    Afire::SceneLoadOptions out{};
    if (options == nullptr) {
        return out;
    }
    out.assetsRoot = options->assetsRoot;
    out.additive = options->additive != 0;
    if (options->sceneNameUtf8 != nullptr) {
        out.sceneName = Afire::Utf8String(options->sceneNameUtf8);
    }
    return out;
}

AfireSceneManagerImpl* AsManager(AfireSceneManager* manager) {
    return reinterpret_cast<AfireSceneManagerImpl*>(manager);
}

}  // namespace

extern "C" {

AfireSceneManager* afire_scene_manager_create(AfireGameWorld* world) {
    if (world == nullptr) {
        return nullptr;
    }
    auto* cppWorld = reinterpret_cast<Afire::GameWorld*>(world);
    return reinterpret_cast<AfireSceneManager*>(new (std::nothrow) AfireSceneManagerImpl(*cppWorld));
}

void afire_scene_manager_destroy(AfireSceneManager* manager) {
    delete AsManager(manager);
}

uint64_t afire_scene_manager_load_from_file(
        AfireSceneManager* manager,
        const char* path,
        const AfireSceneLoadOptions* options) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr || path == nullptr) {
        return static_cast<uint64_t>(Afire::kInvalidSceneInstanceId);
    }
    const Afire::SceneInstanceId id = mgr->sceneMgr.LoadSceneFromFile(path, ToSceneLoadOptions(options));
    return static_cast<uint64_t>(id);
}

uint64_t afire_scene_manager_begin_load_async(
        AfireSceneManager* manager,
        const char* path,
        const AfireSceneLoadOptions* options) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr || path == nullptr) {
        return static_cast<uint64_t>(Afire::kInvalidSceneInstanceId);
    }
    const Afire::SceneInstanceId id = mgr->sceneMgr.BeginLoadSceneAsync(path, ToSceneLoadOptions(options));
    return static_cast<uint64_t>(id);
}

void afire_scene_manager_pump(AfireSceneManager* manager) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr) {
        return;
    }
    mgr->sceneMgr.Pump();
}

int afire_scene_manager_is_scene_ready(AfireSceneManager* manager, const uint64_t instanceId) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr) {
        return 0;
    }
    return mgr->sceneMgr.IsSceneReady(static_cast<Afire::SceneInstanceId>(instanceId)) ? 1 : 0;
}

int afire_scene_manager_has_scene_failed(AfireSceneManager* manager, const uint64_t instanceId) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr) {
        return 0;
    }
    return mgr->sceneMgr.HasSceneFailed(static_cast<Afire::SceneInstanceId>(instanceId)) ? 1 : 0;
}

void afire_scene_manager_unload_scene(AfireSceneManager* manager, const uint64_t instanceId) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr) {
        return;
    }
    mgr->sceneMgr.UnloadScene(static_cast<Afire::SceneInstanceId>(instanceId));
}

void afire_scene_manager_unload_all_scenes(AfireSceneManager* manager) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr) {
        return;
    }
    mgr->sceneMgr.UnloadAllScenes();
}

uint32_t afire_scene_manager_get_loaded_scene_count(AfireSceneManager* manager) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr) {
        return 0;
    }
    return static_cast<uint32_t>(mgr->sceneMgr.GetLoadedSceneCount());
}

uint64_t afire_scene_manager_load_at_spawn_point(
        AfireSceneManager* manager,
        const char* scenePath,
        const char* spawnPointName,
        AfireSceneSpawnPose* outSpawnPose,
        const AfireSceneLoadOptions* options) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr || scenePath == nullptr) {
        if (outSpawnPose != nullptr) {
            *outSpawnPose = AfireSceneSpawnPose{};
        }
        return static_cast<uint64_t>(Afire::kInvalidSceneInstanceId);
    }
    Afire::SceneSpawnPose cppPose{};
    const Afire::SceneInstanceId id = mgr->sceneMgr.LoadSceneAtSpawnPoint(
            scenePath,
            spawnPointName,
            outSpawnPose != nullptr ? &cppPose : nullptr,
            ToSceneLoadOptions(options));
    if (outSpawnPose != nullptr) {
        outSpawnPose->found = cppPose.found ? 1 : 0;
        outSpawnPose->position = Afire::Scripting::FromVector3(cppPose.position);
        outSpawnPose->rotation = Afire::Scripting::FromQuaternion(cppPose.rotation);
        outSpawnPose->spawnObject = reinterpret_cast<AfireGameObject*>(cppPose.object);
    }
    return static_cast<uint64_t>(id);
}

int afire_scene_manager_instantiate_prefab(
        AfireSceneManager* manager,
        const char* prefabPath,
        AfireGameObject* parent,
        const AfireVector3* position,
        const AfireQuaternion* rotation,
        const char* assetsRoot,
        const int additive,
        const int pumpUntilReady,
        AfirePrefabInstantiateResult* outResult,
        AfireGameObject** outRoots,
        const uint32_t outRootsCapacity) {
    AfireSceneManagerImpl* mgr = AsManager(manager);
    if (mgr == nullptr || prefabPath == nullptr) {
        return 0;
    }

    Afire::PrefabInstantiateOptions opts{};
    opts.parent = reinterpret_cast<Afire::GameObject*>(parent);
    if (position != nullptr) {
        opts.position = Afire::Scripting::ToVector3(*position);
    }
    if (rotation != nullptr) {
        opts.rotation = Afire::Scripting::ToQuaternion(*rotation);
    }
    opts.assetsRoot = assetsRoot;
    opts.additive = additive != 0;
    opts.pumpUntilReady = pumpUntilReady != 0;

    const Afire::PrefabInstantiateResult result = mgr->sceneMgr.InstantiatePrefab(prefabPath, opts);

    if (outResult != nullptr) {
        outResult->instanceId = static_cast<uint64_t>(result.instanceId);
        outResult->ready = result.ready ? 1 : 0;
        outResult->rootCount = static_cast<uint32_t>(result.rootObjects.GetSize());
    }

    if (outRoots != nullptr && outRootsCapacity > 0) {
        const std::size_t n = std::min(
                static_cast<std::size_t>(outRootsCapacity),
                result.rootObjects.GetSize());
        for (std::size_t i = 0; i < n; ++i) {
            outRoots[i] = reinterpret_cast<AfireGameObject*>(result.rootObjects[i]);
        }
    }

    return 1;
}

}  // extern "C"

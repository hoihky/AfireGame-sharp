# AfireInterop shared library + optional CoreCLR host.

find_program(AFIRE_PYTHON3 python3)
set(AFIRE_SHARP_ROOT "${CMAKE_SOURCE_DIR}")
set(AFIRE_ENGINE_ROOT "${AFIRE_ENGINE_ROOT}")

if(AFIRE_PYTHON3)
    set(AFIRE_INTEROP_BINDGEN_H "${CMAKE_CURRENT_SOURCE_DIR}/include/afire/scripting/AfireInteropComponentBindings.generated.h")
    set(AFIRE_INTEROP_BINDGEN_CPP "${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropComponentBindings.generated.cpp")
    add_custom_command(
            OUTPUT "${AFIRE_INTEROP_BINDGEN_H}" "${AFIRE_INTEROP_BINDGEN_CPP}"
            COMMAND ${CMAKE_COMMAND} -E env
                    AFIRE_ENGINE_ROOT=${AFIRE_ENGINE_ROOT}
                    AFIRE_SHARP_ROOT=${AFIRE_SHARP_ROOT}
                    ${AFIRE_PYTHON3} "${AFIRE_SHARP_ROOT}/tools/afire_script_bindgen.py"
            DEPENDS "${AFIRE_SHARP_ROOT}/tools/afire_script_bindgen.py"
            COMMENT "Generating AFIRE_SCRIPT_BIND interop thunks (engine headers + sharp outputs)"
            VERBATIM
    )
    add_custom_target(AfireInteropBindingsCodegen DEPENDS
            "${AFIRE_INTEROP_BINDGEN_H}"
            "${AFIRE_INTEROP_BINDGEN_CPP}"
    )
endif()

set(AFIRE_INTEROP_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInterop.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropInternal.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropMath.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropScene.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropSceneManager.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropSignals.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropPlatformer.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropDemo.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropTerrain.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropPhysics2D.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropComponents.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropFoliage.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropComponentFactory.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropGameplay.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireInteropComponentBindings.generated.cpp
)

add_library(AfireInterop SHARED ${AFIRE_INTEROP_SOURCES})
target_compile_features(AfireInterop PUBLIC cxx_std_23)
if(TARGET AfireInteropBindingsCodegen)
    add_dependencies(AfireInterop AfireInteropBindingsCodegen)
endif()
target_compile_definitions(AfireInterop PRIVATE AFIRE_INTEROP_EXPORTS)
target_include_directories(AfireInterop
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${AFIRE_ENGINE_ROOT}/include
        ${AFIRE_ENGINE_ROOT}/build/include
)
target_link_libraries(AfireInterop PUBLIC AfireEngine AfireGameplay)

if(APPLE)
    set_target_properties(AfireInterop PROPERTIES INSTALL_RPATH "@loader_path")
endif()

find_program(AFIRE_DOTNET dotnet)
if(AFIRE_DOTNET)
    set(AFIRE_BINDINGS_PROJECT "${AFIRE_SHARP_ROOT}/scripting/bindings/generated/Afire.Bindings/Afire.Bindings.csproj")
    set(AFIRE_SCRIPTING_PROJECT "${AFIRE_SHARP_ROOT}/scripting/Afire.Scripting/Afire.Scripting.csproj")
    set(AFIRE_HELLO_CS_GAME_PROJECT "${AFIRE_SHARP_ROOT}/scripting/samples/HelloCsGame/HelloCsGame.csproj")
    set(AFIRE_PLATFORMER_CS_GAME_PROJECT "${AFIRE_SHARP_ROOT}/scripting/samples/PlatformerCsGame/PlatformerCsGame.csproj")
    add_custom_target(AfireBindingsBuild
            COMMAND ${AFIRE_DOTNET} build "${AFIRE_BINDINGS_PROJECT}" -c Release -p:NuGetAudit=false
            COMMAND ${AFIRE_DOTNET} build "${AFIRE_SCRIPTING_PROJECT}" -c Release -p:NuGetAudit=false
            WORKING_DIRECTORY ${AFIRE_SHARP_ROOT}
            COMMENT "Building Afire.Bindings + Afire.Scripting (Release)"
    )
    add_dependencies(AfireBindingsBuild AfireInterop)

    add_custom_target(AfireHelloCsGameDebug
            COMMAND ${AFIRE_DOTNET} build "${AFIRE_HELLO_CS_GAME_PROJECT}" -c Debug -p:NuGetAudit=false
            WORKING_DIRECTORY ${AFIRE_SHARP_ROOT}
            COMMENT "Building HelloCsGame (Debug, for script host debugging)"
    )
    add_dependencies(AfireHelloCsGameDebug AfireBindingsBuild)

    add_custom_target(AfirePlatformerCsGameDebug
            COMMAND ${AFIRE_DOTNET} build "${AFIRE_PLATFORMER_CS_GAME_PROJECT}" -c Debug -p:NuGetAudit=false
            WORKING_DIRECTORY ${AFIRE_SHARP_ROOT}
            COMMENT "Building PlatformerCsGame (Debug, for script host)"
    )
    add_dependencies(AfirePlatformerCsGameDebug AfireBindingsBuild)
endif()

if(AFIRE_SHARP_BUILD_SCRIPT_HOST)
    include(${AFIRE_SHARP_ROOT}/cmake/DotNetHost.cmake)
    afire_find_dotnet_host(AFIRE_DOTNET_HOST_INCLUDE AFIRE_NETHOST_LIBRARY)

    add_executable(AfireScriptHost
            ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/AfireScriptHost.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/ManagedGameBridge.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/CoreClrHost.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/src/afire/scripting/HostFxrLoader.cpp
    )
    target_include_directories(AfireScriptHost PRIVATE ${AFIRE_DOTNET_HOST_INCLUDE})
    target_link_libraries(AfireScriptHost PRIVATE AfireEngine AfireInterop ${AFIRE_NETHOST_LIBRARY})
    if(APPLE)
        set_target_properties(AfireScriptHost PROPERTIES BUILD_RPATH "@loader_path")
    endif()
    if(TARGET AfireBindingsBuild)
        add_dependencies(AfireScriptHost AfireBindingsBuild)
    endif()

    set(AFIRE_CLION_RUN_SCRIPT "${AFIRE_SHARP_ROOT}/tools/clion-run-hello-cs-game-debug.sh")
    add_custom_target(AfireRunHelloCsGameDebug
            COMMAND ${CMAKE_COMMAND} -E env
                    AFIRE_ENGINE_ROOT=${AFIRE_ENGINE_ROOT}
                    AFIRE_SHARP_BUILD_DIR=${CMAKE_BINARY_DIR}
                    ${AFIRE_CLION_RUN_SCRIPT}
            USES_TERMINAL
            COMMENT "Run AfireScriptHost with HelloCsGame (Debug); cwd=AFIRE_ENGINE_ROOT"
    )
    add_dependencies(AfireRunHelloCsGameDebug AfireScriptHost AfireHelloCsGameDebug)
endif()

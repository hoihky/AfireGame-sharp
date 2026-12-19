# Afire C ABI (AfireInterop) + optional CoreCLR host (AfireScriptHost).

find_program(AFIRE_PYTHON3 python3)
if (AFIRE_PYTHON3)
    set(AFIRE_INTEROP_BINDGEN_H "${CMAKE_SOURCE_DIR}/include/afire/scripting/AfireInteropComponentBindings.generated.h")
    set(AFIRE_INTEROP_BINDGEN_CPP "${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropComponentBindings.generated.cpp")
    add_custom_command(
            OUTPUT "${AFIRE_INTEROP_BINDGEN_H}" "${AFIRE_INTEROP_BINDGEN_CPP}"
            COMMAND ${AFIRE_PYTHON3} "${CMAKE_SOURCE_DIR}/tools/afire_script_bindgen.py"
            DEPENDS "${CMAKE_SOURCE_DIR}/tools/afire_script_bindgen.py"
            COMMENT "Generating AFIRE_SCRIPT_BIND interop thunks"
            VERBATIM
    )
    add_custom_target(AfireInteropBindingsCodegen DEPENDS
            "${AFIRE_INTEROP_BINDGEN_H}"
            "${AFIRE_INTEROP_BINDGEN_CPP}"
    )
endif ()

set(AFIRE_INTEROP_SOURCES
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInterop.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropInternal.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropMath.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropScene.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropSceneManager.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropSignals.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropPlatformer.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropPhysics2D.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropComponents.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropFoliage.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropComponentFactory.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropGameplay.cpp
        ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireInteropComponentBindings.generated.cpp
)

add_library(AfireInterop SHARED ${AFIRE_INTEROP_SOURCES})
if (TARGET AfireInteropBindingsCodegen)
    add_dependencies(AfireInterop AfireInteropBindingsCodegen)
endif ()
target_compile_definitions(AfireInterop PRIVATE AFIRE_INTEROP_EXPORTS)
target_include_directories(AfireInterop PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(AfireInterop PUBLIC AfireEngine)

if (APPLE)
    set_target_properties(AfireInterop PROPERTIES INSTALL_RPATH "@loader_path")
endif ()

find_program(AFIRE_DOTNET dotnet)
if (AFIRE_DOTNET)
    set(AFIRE_BINDINGS_PROJECT "${CMAKE_SOURCE_DIR}/scripting/bindings/generated/Afire.Bindings/Afire.Bindings.csproj")
    set(AFIRE_SCRIPTING_PROJECT "${CMAKE_SOURCE_DIR}/scripting/Afire.Scripting/Afire.Scripting.csproj")
    set(AFIRE_HELLO_CS_GAME_PROJECT "${CMAKE_SOURCE_DIR}/scripting/samples/HelloCsGame/HelloCsGame.csproj")
    add_custom_target(AfireBindingsBuild
            COMMAND ${AFIRE_DOTNET} build "${AFIRE_BINDINGS_PROJECT}" -c Release -p:NuGetAudit=false
            COMMAND ${AFIRE_DOTNET} build "${AFIRE_SCRIPTING_PROJECT}" -c Release -p:NuGetAudit=false
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            COMMENT "Building Afire.Bindings + Afire.Scripting (Release)"
    )
    add_dependencies(AfireBindingsBuild AfireInterop)

    add_custom_target(AfireScriptingBuild
            COMMAND ${AFIRE_DOTNET} build "${AFIRE_HELLO_CS_GAME_PROJECT}" -c Release -p:NuGetAudit=false
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            COMMENT "Building HelloCsGame sample (Release)"
    )
    add_dependencies(AfireScriptingBuild AfireBindingsBuild)
endif ()

if (AFIRE_BUILD_SCRIPT_HOST)
    include(${CMAKE_CURRENT_LIST_DIR}/cmake/DotNetHost.cmake)
    afire_find_dotnet_host(AFIRE_DOTNET_HOST_INCLUDE AFIRE_NETHOST_LIBRARY)

    add_executable(AfireScriptHost
            ${CMAKE_SOURCE_DIR}/src/afire/scripting/AfireScriptHost.cpp
            ${CMAKE_SOURCE_DIR}/src/afire/scripting/ManagedGameBridge.cpp
            ${CMAKE_SOURCE_DIR}/src/afire/scripting/CoreClrHost.cpp
            ${CMAKE_SOURCE_DIR}/src/afire/scripting/HostFxrLoader.cpp
    )
    target_include_directories(AfireScriptHost PRIVATE ${AFIRE_DOTNET_HOST_INCLUDE})
    target_link_libraries(AfireScriptHost PRIVATE AfireEngine AfireInterop ${AFIRE_NETHOST_LIBRARY})
    if (APPLE)
        set_target_properties(AfireScriptHost PROPERTIES BUILD_RPATH "@loader_path")
    endif ()
    if (TARGET AfireScriptingBuild)
        add_dependencies(AfireScriptHost AfireScriptingBuild)
    endif ()
endif ()

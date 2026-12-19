cmake_minimum_required(VERSION 3.28)
project(AfireSharp VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Path to the Afire C++ engine repository (must expose AfireEngine target or prebuilt lib).
set(AFIRE_ENGINE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../afire" CACHE PATH "Afire engine source root")

if(NOT EXISTS "${AFIRE_ENGINE_ROOT}/CMakeLists.txt")
    message(FATAL_ERROR "AFIRE_ENGINE_ROOT does not contain Afire engine: ${AFIRE_ENGINE_ROOT}")
endif()

set(AFIRE_BUILD_DEMO OFF CACHE BOOL "" FORCE)
set(AFIRE_BUILD_GAMEPLAY ON CACHE BOOL "" FORCE)
set(AFIRE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(AFIRE_BUILD_AFIRE_EDITOR OFF CACHE BOOL "" FORCE)

if(NOT TARGET AfireEngine)
    add_subdirectory("${AFIRE_ENGINE_ROOT}" "${CMAKE_BINARY_DIR}/_afire_engine" EXCLUDE_FROM_ALL)
endif()

option(AFIRE_SHARP_BUILD_SCRIPT_HOST "Build AfireScriptHost (CoreCLR)" OFF)
add_subdirectory(native)

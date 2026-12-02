cmake_minimum_required(VERSION 3.24)

project(ArimuCppFramework
    VERSION 0.1.0
    DESCRIPTION "exe-unity-framework in C++: Siv3D + R3Cpp (async game flow, reactive input, scene-scoped services)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(ARIMU_FRAMEWORK_BUILD_SAMPLE "Build the sample game" ${PROJECT_IS_TOP_LEVEL})

# ---- R3Cpp (https://github.com/jungminna03/R3Cpp) ----
# Set -DR3CPP_SOURCE_DIR=<path> to use a local checkout instead of GitHub.
if(NOT TARGET R3Cpp::R3Cpp)
    include(FetchContent)
    if(R3CPP_SOURCE_DIR)
        FetchContent_Declare(R3Cpp SOURCE_DIR "${R3CPP_SOURCE_DIR}")
    else()
        FetchContent_Declare(R3Cpp
            GIT_REPOSITORY https://github.com/jungminna03/R3Cpp.git
            GIT_TAG        v0.1.1
            GIT_SHALLOW    TRUE)
    endif()
    FetchContent_MakeAvailable(R3Cpp)
endif()

# ---- Siv3D (OpenSiv3D 0.6.16, Windows / MSVC) ----
include(cmake/Siv3D.cmake)

# ---- Framework library ----
file(GLOB_RECURSE ARIMU_FRAMEWORK_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/framework/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/framework/*.hpp")
add_library(ArimuFramework STATIC ${ARIMU_FRAMEWORK_SOURCES})
add_library(ArimuFramework::ArimuFramework ALIAS ArimuFramework)
target_include_directories(ArimuFramework PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/framework")
target_link_libraries(ArimuFramework PUBLIC R3Cpp::R3Cpp)
arimu_framework_use_siv3d(ArimuFramework)

# ---- Sample game ----
if(ARIMU_FRAMEWORK_BUILD_SAMPLE)
    file(GLOB_RECURSE ARIMU_SAMPLE_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/sample/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/sample/*.hpp")
    arimu_framework_add_game(ArimuFrameworkSample
        APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/App"
        SOURCES ${ARIMU_SAMPLE_SOURCES})
    target_include_directories(ArimuFrameworkSample PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/sample")
endif()

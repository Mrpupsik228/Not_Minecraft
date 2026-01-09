cmake_minimum_required(VERSION 4.0)
project(Not_MC VERSION 1.0 LANGUAGES CXX)

set(SRC ${CMAKE_SOURCE_DIR}/src)
set(EXTERNAL_DIR ${CMAKE_SOURCE_DIR}/external)

# set C++ standard to C++23
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 23)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(DEBUG)
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(MSVC)
        # add_compile_options(/O2)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR
           CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        add_compile_options(-O3)
    endif()
endif()

# Turn off building shared libraries by default
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

# Disable GLFW examples, tests, docs, and installation
option(GLFW_BUILD_EXAMPLES "Build the GLFW example programs" OFF)
option(GLFW_BUILD_TESTS "Build the GLFW test programs" OFF)
option(GLFW_BUILD_DOCS "Build the GLFW documentation" OFF)

# Disable GLM Tests and enable fastmath with AVX2 optimizations
option(GLM_ENABLE_FAST_MATH "Enable fast math optimizations" ON)
option(GLM_ENABLE_SIMD_AVX2 "Enable AVX2 optimizations" ON)
option(GLM_BUILD_LIBRARY "Build dynamic/static library" ON)
option(GLM_BUILD_TESTS "Build the test programs" OFF)
option(GLM_ENABLE_CXX_20 "Enable C++ 20" ON)

set(FASTNOISE2_NOISETOOL OFF CACHE BOOL "Build Noise Tool" FORCE)
option(FASTNOISE2_TESTS "Build test" OFF)

# Adding libraries
add_subdirectory(${EXTERNAL_DIR}/FastNoise2)
add_subdirectory(${EXTERNAL_DIR}/glad)
add_subdirectory(${EXTERNAL_DIR}/glfw)
add_subdirectory(${EXTERNAL_DIR}/glm)

# Adding source files
add_executable(${PROJECT_NAME}
    ${SRC}/engine/graphics/mesh.cpp
    ${SRC}/engine/graphics/MeshGeometry.cpp
    ${SRC}/engine/graphics/Shader.cpp
    ${SRC}/engine/graphics/ShaderProgram.cpp
    ${SRC}/engine/utils/FileUtils.cpp
    ${SRC}/engine/io/window.cpp
    ${SRC}/engine/io/input.cpp
    ${SRC}/game/Chunk/Chunk.cpp
    ${SRC}/game/Chunk/ChunkManager.cpp
    ${SRC}/game/Block/BlockRegistry.cpp
    ${SRC}/game/TerrainGenerator.cpp
    ${SRC}/game/Camera.cpp
    ${SRC}/game/PlayerPhysics.cpp
    ${SRC}/game/Player.cpp
    ${SRC}/game/TextureAtlasLoader.cpp
    ${SRC}/game/Block/BlockTextureConfigurator.cpp
    ${SRC}/game/GameConfig.cpp
    ${SRC}/game/Game.cpp
    ${SRC}/main.cpp
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE ${SRC})

# Copy assets to build dir so executable can load them by relative path
file(COPY ${CMAKE_SOURCE_DIR}/assets/shaders DESTINATION ${CMAKE_BINARY_DIR}/assets)
file(COPY ${CMAKE_SOURCE_DIR}/assets/textures DESTINATION ${CMAKE_BINARY_DIR}/assets)

# Link libraries
add_library(chunklib STATIC
    ${SRC}/game/Chunk/Chunk.cpp
    ${SRC}/game/TerrainGenerator.cpp
    ${SRC}/engine/graphics/mesh.cpp
    ${SRC}/engine/graphics/MeshGeometry.cpp
    ${SRC}/game/Block/BlockRegistry.cpp
)

target_include_directories(chunklib PRIVATE ${SRC})
target_link_libraries(chunklib PRIVATE glfw glm glad FastNoise2)

target_link_libraries(${PROJECT_NAME} PRIVATE glfw glm glad FastNoise2 chunklib)

# Small diagnostic test that validates corner-seam behavior
# add_executable(seam_smoke src/tests/SeamSmoke.cpp)
# target_include_directories(seam_smoke PRIVATE ${CMAKE_SOURCE_DIR}/src)
# target_link_libraries(seam_smoke PRIVATE FastNoise2 chunklib)

# add_executable(corner_seam src/tests/CornerSeam.cpp)
# target_include_directories(corner_seam PRIVATE ${CMAKE_SOURCE_DIR}/src)
# target_link_libraries(corner_seam PRIVATE FastNoise2 chunklib)

# add_executable(empty_vox_snapshot src/tests/EmptyVoxelSnapshot.cpp)
# target_include_directories(empty_vox_snapshot PRIVATE ${CMAKE_SOURCE_DIR}/src)
# target_link_libraries(empty_vox_snapshot PRIVATE FastNoise2 chunklib)
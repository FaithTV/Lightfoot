cmake_minimum_required(VERSION 3.11)
project(lightfoot)
# Require modern C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#### Setup Directories ####
#Main output directory
SET(OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/")
# Ouput all DLLs from all libs into main build folder
SET(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIRECTORY})

#### Add External Dependencies ####
add_subdirectory("lib/SFML")
set(SFML_INCS "lib/SFML/include")
link_directories("${CMAKE_BINARY_DIR}/lib/SFML/lib")

add_subdirectory("lib/box2d")
set(B2D_INCS "lib/box2d/include")
link_directories("${CMAKE_BINARY_DIR}/lib/box2d/lib")

#### Libraries ####
# Each library exposes its own folder as a PUBLIC include dir, so anything
# that links it can #include its headers by file name.

# Core engine: entity/component model, game loop + scenes, renderer (letterboxed
# logical resolution), input, physics, resource cache
add_library(engine STATIC
    engine/ecm.cpp
    engine/game_system.cpp
    engine/input.cpp
    engine/renderer.cpp
    engine/physics.cpp)
target_include_directories(engine PUBLIC engine ${SFML_INCS} ${B2D_INCS})
target_link_libraries(engine PUBLIC sfml-graphics sfml-audio box2d)

# sfml-audio needs OpenAL at runtime: ship the DLL next to the executables.
set(OPENAL_DLL "${PROJECT_SOURCE_DIR}/lib/SFML/extlibs/bin/x64/openal32.dll")
add_custom_target(copy_openal ALL COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${OPENAL_DLL}" "${OUTPUT_DIRECTORY}")

# Reusable components: shape/sprite rendering, path following, physics bodies
add_library(engine_components STATIC
    engine/components/graphics_cmps.cpp
    engine/components/pathfinding_cmp.cpp
    engine/components/physics_cmp.cpp)
target_include_directories(engine_components PUBLIC engine/components)
target_link_libraries(engine_components PUBLIC engine)

# AI: state machines, A*
add_library(engine_ai STATIC
    engine/ai/state_machine.cpp
    engine/ai/astar.cpp)
target_include_directories(engine_ai PUBLIC engine/ai)
target_link_libraries(engine_ai PUBLIC engine)

# Tile-based level loading
add_library(tile_level STATIC tile_level_loader/level_system.cpp)
target_include_directories(tile_level PUBLIC tile_level_loader ${SFML_INCS})
target_link_libraries(tile_level PUBLIC sfml-graphics)

#### Resources ####
add_custom_target(copy_resources ALL COMMAND ${CMAKE_COMMAND}
  -E copy_directory
    "${PROJECT_SOURCE_DIR}/resources"
    ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources
)

#### Lightfoot ####
file(GLOB_RECURSE LIGHTFOOT_SOURCES CONFIGURE_DEPENDS game/*.cpp game/*.hpp)
add_executable(lightfoot ${LIGHTFOOT_SOURCES})
target_include_directories(lightfoot PRIVATE game game/scenes game/player game/world game/guards)
target_link_libraries(lightfoot engine engine_components engine_ai tile_level)
set_target_properties(lightfoot
    PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY
    ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$(Configuration)
)
add_dependencies(lightfoot copy_resources copy_openal)

#### Asset tools (optional, not built by default) ####
# Re-encodes WAV as Ogg Vorbis with SFML's encoder (music; see tools/wav_to_ogg.cpp).
add_executable(wav_to_ogg EXCLUDE_FROM_ALL tools/wav_to_ogg.cpp)
target_include_directories(wav_to_ogg PRIVATE ${SFML_INCS})
target_link_libraries(wav_to_ogg sfml-audio)

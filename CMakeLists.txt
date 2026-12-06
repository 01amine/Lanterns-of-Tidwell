cmake_minimum_required(VERSION 3.24)
project(Tidewell LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED CONFIG)
include(FetchContent)
FetchContent_Declare(stb GIT_REPOSITORY https://github.com/nothings/stb.git GIT_TAG master GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(stb)
FetchContent_Declare(miniaudio GIT_REPOSITORY https://github.com/mackron/miniaudio.git GIT_TAG 0.11.22 GIT_SHALLOW TRUE SOURCE_SUBDIR none)
FetchContent_MakeAvailable(miniaudio)

find_program(GLSLC glslc HINTS $ENV{VULKAN_SDK}/bin REQUIRED)

# --- simulation core (no rendering deps, unit tested) ---
add_library(tidewell_sim game/sim/strategies.cpp game/sim/tournament.cpp game/sim/games.cpp)
target_include_directories(tidewell_sim PUBLIC game)

# --- shaders -> SPIR-V ---
set(SHADER_SRC assets/shaders/sprite.vert assets/shaders/sprite.frag)
set(SPV_OUT)
foreach(src ${SHADER_SRC})
  get_filename_component(name ${src} NAME)
  set(out ${CMAKE_BINARY_DIR}/shaders/${name}.spv)
  add_custom_command(OUTPUT ${out}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/shaders
    COMMAND ${GLSLC} ${CMAKE_SOURCE_DIR}/${src} -o ${out}
    DEPENDS ${src})
  list(APPEND SPV_OUT ${out})
endforeach()
add_custom_target(shaders DEPENDS ${SPV_OUT})

# --- game executable ---
add_executable(tidewell game/main.cpp game/world.cpp game/ui.cpp game/acts/act1_harbor.cpp game/acts/act2_market.cpp game/acts/act3_fog.cpp game/acts/act4_reef.cpp game/acts/act5_hill.cpp game/acts/act6_cove.cpp game/acts/act7_epilogue.cpp engine/audio/audio.cpp
  engine/platform/window.cpp engine/render/vk_context.cpp engine/render/font.cpp engine/render/stb_impl.cpp)
target_include_directories(tidewell PRIVATE engine game ${stb_SOURCE_DIR} ${miniaudio_SOURCE_DIR})
target_link_libraries(tidewell PRIVATE tidewell_sim Vulkan::Vulkan SDL3::SDL3)
target_compile_definitions(tidewell PRIVATE TW_SHADER_DIR="${CMAKE_BINARY_DIR}/shaders" TW_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")
add_dependencies(tidewell shaders)

enable_testing()
add_executable(sim_tests tests/sim_tests.cpp)
target_link_libraries(sim_tests PRIVATE tidewell_sim)
add_test(NAME sim_tests COMMAND sim_tests)

if(APPLE)
  target_link_libraries(tidewell PRIVATE objc)
endif()

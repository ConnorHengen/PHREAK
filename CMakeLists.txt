cmake_minimum_required(VERSION 3.20)
project(PHREAK LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "")
set(SDL_STATIC ON CACHE BOOL "")
set(SDL_TEST OFF CACHE BOOL "")
FetchContent_Declare(SDL2 URL https://www.libsdl.org/release/SDL2-2.32.8.tar.gz URL_HASH SHA256=0ca83e9c9b31e18288c7ec811108e58bac1f1bb5ec6577ad386830eac51c787e)
# Avoid SDL2 resetting the minimum CMake version for its optional ccache probe.
# Compiler caching can still be set with CMAKE_C_COMPILER_LAUNCHER.
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(SDL_CCACHE OFF)
FetchContent_MakeAvailable(SDL2)
add_executable(phreak main.cpp libraries.cpp)
target_link_libraries(phreak PRIVATE SDL2::SDL2-static)
add_custom_command(TARGET phreak POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:phreak>/assets")
enable_testing()
add_test(NAME exchange COMMAND phreak --test)

set(OVERRIDE_CXX_FLAGS OFF CACHE BOOL "" FORCE)
set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
set(CPP_EXCEPTIONS_ENABLED ON CACHE BOOL "" FORCE)
set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)
foreach(simd AVX AVX2 AVX512 F16C FMADD LZCNT TZCNT SSE4_1 SSE4_2)
  set(USE_${simd} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(JoltPhysics URL https://codeload.github.com/jrouwe/JoltPhysics/tar.gz/refs/tags/v5.3.0
  URL_HASH SHA256=e7f9621e480646c434150e1fbe3a9410f4ec4b04ffe54791e0678326b741b918
  SOURCE_SUBDIR Build)
FetchContent_MakeAvailable(JoltPhysics)
target_link_libraries(phreak PRIVATE Jolt)
target_sources(phreak PRIVATE dynamics.cpp)

find_package(Threads REQUIRED)
target_include_directories(phreak PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(phreak PRIVATE Threads::Threads)
if(WIN32)
  target_sources(phreak PRIVATE engine/renderer/dx11.cpp)
  target_link_libraries(phreak PRIVATE d3d11 d3dcompiler)
elseif(APPLE)
  FetchContent_Declare(metal_cpp
    URL https://developer.apple.com/metal/cpp/files/metal-cpp_macOS15_iOS18.zip
    URL_HASH SHA256=0433df1e0ab13c2b0becbd78665071e3fa28381e9714a3fce28a497892b8a184)
  FetchContent_MakeAvailable(metal_cpp)
  target_include_directories(phreak SYSTEM PRIVATE "${metal_cpp_SOURCE_DIR}" "${metal_cpp_SOURCE_DIR}/metal-cpp")
  target_sources(phreak PRIVATE engine/renderer/metal.cpp)
  target_link_libraries(phreak PRIVATE "-framework Metal" "-framework QuartzCore" "-framework Foundation")
endif()
add_test(NAME render_packets COMMAND phreak --render-check)
target_sources(phreak PRIVATE engine/audio/mixer.cpp)

# Baseline H.264 decoder for local story movies. No OS video player required.
FetchContent_Declare(h264bsd
  URL https://codeload.github.com/oneam/h264bsd/tar.gz/42bcb5d753ad86d84903354bf3c68423c28adb7b
  URL_HASH SHA256=fae8563cc3d7980d23facbd781daa4dec737e8a78785967c4f9f5ffcaf922d32)
FetchContent_MakeAvailable(h264bsd)
file(GLOB DECODER_SOURCES "${h264bsd_SOURCE_DIR}/src/*.c")
add_library(story_video STATIC engine/media/movie.c ${DECODER_SOURCES})
target_include_directories(story_video PRIVATE vendor "${h264bsd_SOURCE_DIR}/src")
target_link_libraries(phreak PRIVATE story_video)

# Explicit refresh for artists changing only media between builds.
add_custom_target(refresh_assets
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:phreak>/assets"
  DEPENDS phreak VERBATIM)

# Recast's compact heightfield is the walk graph for local steering.
file(GLOB RECAST_SRC CONFIGURE_DEPENDS vendor/Recast/Source/*.cpp)
add_library(everest_navigation STATIC ${RECAST_SRC})
target_include_directories(everest_navigation PUBLIC vendor/Recast/Include)
target_link_libraries(phreak PRIVATE everest_navigation)
target_sources(phreak PRIVATE engine/renderer/turbulence.cpp)

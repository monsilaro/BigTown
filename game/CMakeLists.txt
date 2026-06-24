cmake_minimum_required(VERSION 3.16)
project(city_builder CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# CMake 4.x removed compatibility with cmake_minimum_required < 3.5, which
# raylib 5.5's bundled glfw still declares. This lets those subprojects configure.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

include(FetchContent)
FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

# The playable city-builder (zoning + economy + earned era render tiers).
add_executable(game
  src/main.cpp
  src/CityGen.cpp
  src/CityRender.cpp
  src/Game.cpp
)
target_include_directories(game PRIVATE external src)
target_link_libraries(game PRIVATE raylib)

# Headless game-logic test (no window): develop/economy/eras/bulldoze/save-load.
add_executable(gametest
  src/game_test.cpp
  src/Game.cpp
  src/CityGen.cpp
)
target_include_directories(gametest PRIVATE external src)
target_link_libraries(gametest PRIVATE raylib)

# Headless simulation test (no window): Phase-1 A* harvest->deposit regression.
# (Phase-1 sources are kept and still exercised here even though `game` no longer runs them.)
add_executable(simtest
  src/sim_test.cpp
  src/World.cpp
  src/Pathfind.cpp
  src/Buildings.cpp
  src/Citizens.cpp
)
target_include_directories(simtest PRIVATE external src)
target_link_libraries(simtest PRIVATE raylib)

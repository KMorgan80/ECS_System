cmake_minimum_required(VERSION 3.20)
project(FORGE VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.4.0
)
FetchContent_MakeAvailable(Catch2)

add_library(forge_core STATIC
    src/core/EntityManager.cpp
    src/core/ComponentRegistry.cpp
    src/core/SystemManager.cpp
    src/core/World.cpp
)
target_include_directories(forge_core PUBLIC include)
target_compile_options(forge_core PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

add_executable(forge
    src/main.cpp
    src/systems/InitiativeSystem.cpp
    src/systems/CombatSystem.cpp
    src/systems/AbilitySystem.cpp
    src/systems/DeathSystem.cpp
    src/systems/RenderSystem.cpp
    src/simulation/Spawner.cpp
)
target_link_libraries(forge PRIVATE forge_core)
target_compile_options(forge PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

enable_testing()

add_executable(forge_tests tests/test_ecs.cpp)
target_link_libraries(forge_tests PRIVATE forge_core Catch2::Catch2WithMain)

include(CTest)
include(Catch)
catch_discover_tests(forge_tests)

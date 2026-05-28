#RUN cmake -B build when making changes here
#otherwise just use cmake --build build

#Cmake version I have 
cmake_minimum_required(VERSION 4.3.2)
#Name of the project, version, and used languages
project(FORGE VERSION 0.0.1 LANGUAGES CXX)

#Sets c++ version to 20 and makes it a hard requirement
#Also prevents compilers from doing their own special things
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

#Creates the library for the core stuff, no sim or systems
#MUST include any cpp files in the src/core folder
#Split from the exe for unit testing
add_library(forge_core STATIC 
    src/core/EntityManager.cpp
    src/core/ComponentRegistry.cpp
    src/core/SystemManager.cpp
    src/core/World.cpp
)

#Tells other parts where to find the include files
#Prevents me from having to make file paths in the includes
target_include_directories(forge_core PUBLIC include)

#This tells the compilers what warnings to send out
#allows me to keep my codebase good and clean
target_compile_options(forge_core PRIVATE 
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

#Creates the actual exe for forge
#MUST include the CPPs not in src/core
add_executable(forge
    src/main.cpp
    src/systems/InitiativeSystem.cpp
    src/systems/CombatSystem.cpp
    src/systems/AbilitySystem.cpp
    src/systems/DeathSystem.cpp
    src/systems/RenderSystem.cpp
    src/simulation/Spawner.cpp
)
#Same stuff as above for forge_core
#just linking to forge_core not grabbing the files
target_link_libraries(forge PRIVATE forge_core)

target_compile_options(forge PRIVATE 
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)
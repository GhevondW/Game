cmake_minimum_required(VERSION 3.16)

project(Match3Game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to a Release build for single-config generators when nothing is set.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# --- SFML (2.x) -------------------------------------------------------------
# Use a system install when one is available (config package, SFML >= 2.5);
# otherwise fetch and build SFML 2.6.1 from source so the project is
# self-contained and builds out of the box.
find_package(SFML 2 COMPONENTS graphics window system QUIET)

if(NOT TARGET sfml-graphics)
    message(STATUS "System SFML not found - fetching SFML 2.6.1 via FetchContent")
    include(FetchContent)
    set(SFML_BUILD_AUDIO    OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK  OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_DOC      OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG        2.6.1)
    FetchContent_MakeAvailable(SFML)
endif()

# --- Target -----------------------------------------------------------------
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_SOURCE_DIR}/src/*.h")

add_executable(Match3Game ${SOURCES})

target_include_directories(Match3Game PRIVATE
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/Dependencies/nlohmann/include")

target_link_libraries(Match3Game PRIVATE
    sfml-graphics
    sfml-window
    sfml-system)

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    PROPERTY VS_STARTUP_PROJECT Match3Game)

# Copy resources next to the executable after every build. Using
# $<TARGET_FILE_DIR:...> makes this work for both single-config (build/) and
# multi-config (build/Debug/, build/Release/) generators.
add_custom_command(TARGET Match3Game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:Match3Game>/resources"
    COMMENT "Copying resources next to the executable")

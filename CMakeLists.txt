cmake_minimum_required(VERSION 3.20)

project(Rui VERSION 0.1.0 DESCRIPTION "Rui AI agent" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(RuiBuildTests "Build Rui tests" ON)

add_library(RuiBuildOptions INTERFACE)
target_include_directories(RuiBuildOptions INTERFACE "${PROJECT_SOURCE_DIR}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(RuiBuildOptions INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# Applies the shared build options and the central PCH to a Rui target.
function(RuiConfigureTarget Target)
    target_link_libraries(${Target} PUBLIC RuiBuildOptions)
    target_precompile_headers(${Target} PRIVATE "${PROJECT_SOURCE_DIR}/PCH/PCH.h")
endfunction()

set(RuiSystems Core Models Chats Memory Personality Permissions Skills Tools Agent Cli)

foreach(System IN LISTS RuiSystems)
    add_subdirectory(${System})
endforeach()

if(RuiBuildTests)
    enable_testing()
    add_subdirectory(Tests)
endif()

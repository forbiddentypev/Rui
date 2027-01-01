cmake_minimum_required(VERSION 3.20)

project(Wryden VERSION 0.1.0 DESCRIPTION "Wryden AI agent" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(WrydenBuildTests "Build Wryden tests" ON)
option(WrydenBuildEditor "Build the Qt 6 graphical Editor" ON)

add_library(WrydenBuildOptions INTERFACE)
target_include_directories(WrydenBuildOptions INTERFACE "${PROJECT_SOURCE_DIR}/Code")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(WrydenBuildOptions INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# Applies the shared build options and the central PCH to a Wryden target.
function(WrydenConfigureTarget Target)
    target_link_libraries(${Target} PUBLIC WrydenBuildOptions)
    target_precompile_headers(${Target} PRIVATE "${PROJECT_SOURCE_DIR}/Code/PCH/PCH.h")
endfunction()

if(WrydenBuildTests)
    enable_testing()
endif()

add_subdirectory(Code)

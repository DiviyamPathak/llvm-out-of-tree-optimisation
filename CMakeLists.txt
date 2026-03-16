cmake_minimum_required(VERSION 3.16)
project(MyPassPlugin)

# Modern LLVM requires C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Generate compile_commands.json for IDEs (VS Code, CLion, clangd)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find your pre-built LLVM package
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

# Include LLVM directories and definitions
include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

# Add our pass as a MODULE library (dynamically loaded at runtime)
add_library(MyPass MODULE MyPass.cpp)

# Position independent code is required for plugins
set_target_properties(MyPass PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    PREFIX ""
)

# On macOS, allow unresolved LLVM symbols when building the plugin
if(APPLE)
    set_target_properties(MyPass PROPERTIES LINK_FLAGS "-undefined dynamic_lookup")
endif()
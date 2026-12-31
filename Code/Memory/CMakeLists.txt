add_library(WrydenMemory STATIC
    Storage/MemoryStore.cpp
)
WrydenConfigureTarget(WrydenMemory)
target_include_directories(WrydenMemory SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(WrydenMemory PUBLIC WrydenCore)

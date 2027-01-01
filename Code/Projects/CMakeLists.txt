add_library(WrydenProjects STATIC
    Storage/ProjectStore.cpp
)
WrydenConfigureTarget(WrydenProjects)
target_include_directories(WrydenProjects SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(WrydenProjects PUBLIC WrydenCore)

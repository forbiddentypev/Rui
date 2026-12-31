add_library(WrydenPermissions STATIC
    Policy/PermissionPolicy.cpp
)
WrydenConfigureTarget(WrydenPermissions)
target_include_directories(WrydenPermissions SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(WrydenPermissions PUBLIC WrydenCore)

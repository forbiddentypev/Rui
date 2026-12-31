add_library(WrydenTools STATIC
    Registry/ToolRegistry.cpp
)
WrydenConfigureTarget(WrydenTools)
target_link_libraries(WrydenTools PUBLIC WrydenCore WrydenPermissions)

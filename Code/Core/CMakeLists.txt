add_library(WrydenCore STATIC
    Config/DataDirectory.cpp
    Config/Version.cpp
)
WrydenConfigureTarget(WrydenCore)
target_compile_definitions(WrydenCore PRIVATE WrydenVersionText="${PROJECT_VERSION}")

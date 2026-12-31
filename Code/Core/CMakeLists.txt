add_library(RuiCore STATIC
    Config/DataDirectory.cpp
    Config/Version.cpp
)
RuiConfigureTarget(RuiCore)
target_compile_definitions(RuiCore PRIVATE RuiVersionText="${PROJECT_VERSION}")

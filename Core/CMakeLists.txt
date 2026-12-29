add_library(RuiCore STATIC Config/Version.cpp)
RuiConfigureTarget(RuiCore)
target_compile_definitions(RuiCore PRIVATE RuiVersionText="${PROJECT_VERSION}")

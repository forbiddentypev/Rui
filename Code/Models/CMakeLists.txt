find_package(Threads REQUIRED)

add_library(RuiModels STATIC
    LlamaCpp/LlamaCppClient.cpp
    LlamaCpp/StreamParser.cpp
)
RuiConfigureTarget(RuiModels)
target_include_directories(RuiModels SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(RuiModels PUBLIC RuiCore Threads::Threads)

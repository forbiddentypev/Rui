find_package(Threads REQUIRED)

add_library(WrydenModels STATIC
    Interface/ModelClient.cpp
    LlamaCpp/LlamaCppClient.cpp
    LlamaCpp/StreamParser.cpp
)
WrydenConfigureTarget(WrydenModels)
target_include_directories(WrydenModels SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(WrydenModels PUBLIC WrydenCore Threads::Threads)

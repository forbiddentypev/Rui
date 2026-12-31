add_library(WrydenChats STATIC
    Sessions/ChatSessions.cpp
    Storage/ChatStorage.cpp
)
WrydenConfigureTarget(WrydenChats)
target_include_directories(WrydenChats SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(WrydenChats PUBLIC WrydenCore)

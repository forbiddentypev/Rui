add_library(RuiChats STATIC
    Sessions/ChatSessions.cpp
    Storage/ChatStorage.cpp
)
RuiConfigureTarget(RuiChats)
target_include_directories(RuiChats SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(RuiChats PUBLIC RuiCore)

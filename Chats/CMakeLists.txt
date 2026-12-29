add_library(RuiChats STATIC Chats.h)
set_target_properties(RuiChats PROPERTIES LINKER_LANGUAGE CXX)
RuiConfigureTarget(RuiChats)
target_link_libraries(RuiChats PUBLIC RuiCore)

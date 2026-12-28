add_library(RuiAgent STATIC Agent.h)
set_target_properties(RuiAgent PROPERTIES LINKER_LANGUAGE CXX)
RuiConfigureTarget(RuiAgent)
target_link_libraries(RuiAgent PUBLIC RuiCore RuiModels RuiChats RuiMemory RuiPersonality RuiPermissions RuiSkills RuiTools)

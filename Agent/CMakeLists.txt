add_library(RuiAgent STATIC
    Context/ContextBuilder.cpp
    Loop/AgentLoop.cpp
)
RuiConfigureTarget(RuiAgent)
target_link_libraries(RuiAgent PUBLIC RuiCore RuiModels RuiChats RuiMemory RuiPersonality RuiPermissions RuiSkills RuiTools)

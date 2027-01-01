add_library(WrydenAgent STATIC
    Application/WrydenApplication.cpp
    Context/ContextBuilder.cpp
    Loop/AgentLoop.cpp
)
WrydenConfigureTarget(WrydenAgent)
target_link_libraries(WrydenAgent PUBLIC WrydenCore WrydenModels WrydenChats WrydenMemory WrydenPersonality WrydenPermissions WrydenSkills WrydenTools WrydenProjects)

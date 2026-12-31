set(WrydenSystems Core Models Chats Memory Personality Permissions Skills Tools Agent Cli)

foreach(System IN LISTS WrydenSystems)
    add_subdirectory(${System})
endforeach()

if(WrydenBuildTests)
    add_subdirectory(Tests)
endif()

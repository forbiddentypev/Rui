set(RuiSystems Core Models Chats Memory Personality Permissions Skills Tools Agent Cli)

foreach(System IN LISTS RuiSystems)
    add_subdirectory(${System})
endforeach()

if(RuiBuildTests)
    add_subdirectory(Tests)
endif()

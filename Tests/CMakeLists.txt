add_executable(RuiCliTests Cli/CommandTests.cpp)
RuiConfigureTarget(RuiCliTests)
target_link_libraries(RuiCliTests PRIVATE RuiCli)
add_test(NAME CliTests COMMAND RuiCliTests)

# Compile every umbrella header on its own.
set(UmbrellaSources)
foreach(System IN LISTS RuiSystems)
    set(Source "${CMAKE_CURRENT_BINARY_DIR}/Umbrellas/${System}Umbrella.cpp")
    file(CONFIGURE OUTPUT "${Source}" CONTENT "#include <PCH/PCH.h>\n\n#include <${System}/${System}.h>\n")
    list(APPEND UmbrellaSources "${Source}")
endforeach()
add_library(RuiUmbrellaTests OBJECT ${UmbrellaSources})
RuiConfigureTarget(RuiUmbrellaTests)

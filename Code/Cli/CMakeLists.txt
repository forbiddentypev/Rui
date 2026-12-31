add_library(RuiCli STATIC
    Application/Application.cpp
    Commands/CommandDispatcher.cpp
    Input/Interrupt.cpp
    Input/LineEditor.cpp
    Rendering/Canvas.cpp
    Rendering/Motion.cpp
    Rendering/Renderer.cpp
    Rendering/Screens.cpp
    Rendering/SystemStatus.cpp
)
RuiConfigureTarget(RuiCli)
target_link_libraries(RuiCli PUBLIC RuiAgent)

add_executable(Wryden Application/Main.cpp)
RuiConfigureTarget(Wryden)
target_link_libraries(Wryden PRIVATE RuiCli)
set_target_properties(Wryden PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

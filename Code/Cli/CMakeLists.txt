add_library(WrydenCli STATIC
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
WrydenConfigureTarget(WrydenCli)
target_link_libraries(WrydenCli PUBLIC WrydenAgent)

add_executable(Wryden Application/Main.cpp)
WrydenConfigureTarget(Wryden)
target_link_libraries(Wryden PRIVATE WrydenCli)
set_target_properties(Wryden PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

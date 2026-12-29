add_library(RuiCli STATIC
    Application/Application.cpp
    Commands/CommandDispatcher.cpp
    Input/Interrupt.cpp
    Rendering/Renderer.cpp
)
RuiConfigureTarget(RuiCli)
target_link_libraries(RuiCli PUBLIC RuiAgent)

add_executable(Rui Application/Main.cpp)
RuiConfigureTarget(Rui)
target_link_libraries(Rui PRIVATE RuiCli)
set_target_properties(Rui PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

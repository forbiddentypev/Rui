#include <PCH/PCH.h>

#include <Cli/Cli.h>

namespace
{

int FailureCount = 0;

void Check(bool Condition, std::string_view Name)
{
    if (!Condition)
    {
        std::cerr << "Failed: " << Name << '\n';
        ++FailureCount;
    }
}

}

int main()
{
    Check(Rui::DispatchCommand("").Output.empty(), "empty line is ignored");
    Check(Rui::DispatchCommand(" \t ").Output.empty(), "blank line is ignored");
    Check(Rui::DispatchCommand("/exit").ShouldExit, "/exit exits");
    Check(Rui::DispatchCommand("  /quit  ").ShouldExit, "/quit exits with spaces");
    Check(!Rui::DispatchCommand("/help").ShouldExit, "/help stays");
    Check(Rui::DispatchCommand("/version").Output.starts_with("Rui "), "/version names Rui");
    Check(Rui::DispatchCommand("/nothing").Output.starts_with("Unknown command"), "unknown command");
    Check(Rui::DispatchCommand("hello").Output == "No model is connected yet.", "chat without model");
    return FailureCount == 0 ? 0 : 1;
}

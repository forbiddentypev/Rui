#include <PCH/PCH.h>

#include <Cli/Cli.h>

#include "Tests/Support/Check.h"

int main()
{
    using Rui::DispatchCommand;
    using Rui::Testing::Check;

    Check(DispatchCommand("").Message.empty(), "empty line is ignored");
    Check(DispatchCommand(" \t ").Message.empty(), "blank line is ignored");
    Check(DispatchCommand("/exit").ShouldExit, "/exit exits");
    Check(DispatchCommand("  /quit  ").ShouldExit, "/quit exits with spaces");
    Check(!DispatchCommand("/help").ShouldExit, "/help stays");
    Check(DispatchCommand("/clear").ClearHistory, "/clear clears");
    Check(DispatchCommand("/version").Output.starts_with("Rui "), "/version names Rui");
    Check(DispatchCommand("/nothing").Output.starts_with("Unknown command"), "unknown command");
    Check(DispatchCommand("/nothing").Message.empty(), "unknown command is not sent");
    Check(DispatchCommand("  hello ").Message == "hello", "text goes to the model");
    return Rui::Testing::Finish();
}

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
    Check(DispatchCommand("/help").Output.find("/chats") != std::string::npos, "/help lists chats");
    Check(DispatchCommand("/clear").ClearHistory, "/clear clears");
    Check(DispatchCommand("/new").ClearHistory, "/new starts a new chat");
    Check(DispatchCommand("/chats").ListChats, "/chats asks for a listing");
    Check(DispatchCommand("/open 2").OpenChat == 2, "/open parses a number");
    Check(DispatchCommand("  /open   12  ").OpenChat == 12, "/open allows spaces");
    Check(DispatchCommand("/open").Output.starts_with("Usage:"), "/open needs a number");
    Check(!DispatchCommand("/open").OpenChat, "/open without a number does nothing");
    Check(DispatchCommand("/open abc").Output.starts_with("Usage:"), "/open rejects text");
    Check(DispatchCommand("/open 0").Output.starts_with("Usage:"), "/open rejects zero");
    Check(DispatchCommand("/open -1").Output.starts_with("Usage:"), "/open rejects minus");
    Check(DispatchCommand("/open 999999999999999999999999999999").Output.starts_with("Usage:"),
          "/open rejects overflow");
    Check(DispatchCommand("/delete 3").DeleteChat == 3, "/delete parses a number");
    Check(DispatchCommand("/delete").Output.starts_with("Usage:"), "/delete needs a number");
    Check(DispatchCommand("/delete x").Output.starts_with("Usage:"), "/delete rejects text");
    Check(DispatchCommand("/version").Output.starts_with("Rui "), "/version names Rui");
    Check(DispatchCommand("/nothing").Output.starts_with("Unknown command"), "unknown command");
    Check(DispatchCommand("/nothing").Message.empty(), "unknown command is not sent");
    Check(DispatchCommand("  hello ").Message == "hello", "text goes to the model");
    return Rui::Testing::Finish();
}

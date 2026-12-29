#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Cli/Commands/CommandDispatcher.h"

namespace Rui
{

CommandResult DispatchCommand(std::string_view Line)
{
    const auto First = Line.find_first_not_of(" \t\r");
    if (First == std::string_view::npos)
    {
        return {};
    }
    const auto Last = Line.find_last_not_of(" \t\r");
    const std::string_view Text = Line.substr(First, Last - First + 1);

    if (Text == "/exit" || Text == "/quit")
    {
        return {"Goodbye.", true};
    }
    if (Text == "/help")
    {
        return {"/help     Show this help\n"
                "/version  Show the version\n"
                "/clear    Forget this conversation\n"
                "/exit     Leave Rui (also /quit or Ctrl+D)\n"
                "Ctrl+C stops a reply."};
    }
    if (Text == "/clear")
    {
        return {"Conversation cleared.", false, true};
    }
    if (Text == "/version")
    {
        return {"Rui " + std::string(GetVersion())};
    }
    if (Text.front() == '/')
    {
        return {"Unknown command: " + std::string(Text) + ". Type /help."};
    }
    return {{}, false, false, std::string(Text)};
}

}

#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

struct CommandResult
{
    std::string Output;
    bool ShouldExit = false;
    bool ClearHistory = false;
    std::string Message{}; // Text to send to the model, if any.
    bool ListChats = false;
    std::optional<std::size_t> OpenChat;   // One-based number from the last /chats list.
    std::optional<std::size_t> DeleteChat; // One-based number from the last /chats list.
    bool ShowStatus = false;
};

// Command names offered by Tab completion.
const std::vector<std::string>& CommandNames();

CommandResult DispatchCommand(std::string_view Line);

}

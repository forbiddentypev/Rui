#pragma once

#include <PCH/PCH.h>

namespace Rui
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
};

CommandResult DispatchCommand(std::string_view Line);

}

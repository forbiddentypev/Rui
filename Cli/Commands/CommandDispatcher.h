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
};

CommandResult DispatchCommand(std::string_view Line);

}

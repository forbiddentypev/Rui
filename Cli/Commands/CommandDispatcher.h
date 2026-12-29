#pragma once

#include <PCH/PCH.h>

namespace Rui
{

struct CommandResult
{
    std::string Output;
    bool ShouldExit = false;
};

CommandResult DispatchCommand(std::string_view Line);

}

#pragma once

#include <PCH/PCH.h>

#include "Cli/Rendering/SystemStatus.h"

namespace Wryden
{

struct HomeInfo
{
    std::string Version;
    std::string ModelName; // Empty when no model is connected.
    std::string Platform;
    std::string Uptime;
    std::string UserName;
    SystemStatus Status;
};

struct PromptInfo
{
    bool Online = false;
    std::string Message; // Shown after the online state.
    std::string Input;
    std::size_t Cursor = 0; // Byte offset into Input.
    std::string MotionFrame;
    std::string Activity;
};

struct PromptView
{
    std::vector<std::string> Lines;
    int CursorRow = 0;
    int CursorColumn = 0;
};

std::vector<std::string> BuildHomeScreen(const HomeInfo& Info, int Columns, bool Colored);
std::vector<std::string> BuildUserBubble(std::string_view Text, int Columns, bool Colored);
PromptView BuildPrompt(const PromptInfo& Info, int Columns, bool Colored);

}

#pragma once

#include <PCH/PCH.h>

namespace Rui
{

enum class MessageRole
{
    System,
    User,
    Assistant
};

struct ChatMessage
{
    MessageRole Role = MessageRole::User;
    std::string Content;
};

}

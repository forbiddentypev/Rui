#pragma once

#include <PCH/PCH.h>

namespace Wryden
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

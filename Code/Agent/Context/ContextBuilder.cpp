#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Agent/Context/ContextBuilder.h"

namespace Wryden
{

std::vector<ChatMessage> BuildContext(const std::vector<ChatMessage>& History, std::size_t ContextLength)
{
    if (ContextLength == 0 || History.empty())
    {
        return History;
    }

    // Estimate: about 4 bytes per token, leaving a quarter of the context for
    // the reply.
    const std::size_t Budget = ContextLength * 3;
    std::size_t Used = 0;
    for (const ChatMessage& Message : History)
    {
        if (Message.Role == MessageRole::System)
        {
            Used += Message.Content.size();
        }
    }

    std::size_t First = History.size() - 1;
    Used += History[First].Content.size();
    while (First > 0)
    {
        const ChatMessage& Older = History[First - 1];
        if (Older.Role != MessageRole::System)
        {
            if (Used + Older.Content.size() > Budget)
            {
                break;
            }
            Used += Older.Content.size();
        }
        --First;
    }
    // Never start the conversation with a reply whose question was dropped.
    while (First + 1 < History.size() && History[First].Role == MessageRole::Assistant)
    {
        ++First;
    }

    std::vector<ChatMessage> Context;
    for (std::size_t Index = 0; Index < History.size(); ++Index)
    {
        if (Index >= First || History[Index].Role == MessageRole::System)
        {
            Context.push_back(History[Index]);
        }
    }
    return Context;
}

}

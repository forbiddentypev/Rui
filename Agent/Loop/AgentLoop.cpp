#include <PCH/PCH.h>

#include <Core/Core.h>
#include <Models/Models.h>

#include "Agent/Context/ContextBuilder.h"
#include "Agent/Loop/AgentLoop.h"

namespace Rui
{

AgentLoop::AgentLoop(ModelClient& ActiveModel)
    : Model(ActiveModel)
{
}

GenerationResult AgentLoop::Respond(std::string_view Input,
                                    const TokenCallback& OnToken,
                                    const std::atomic<bool>& Cancel)
{
    // Asked again until known, because the server may start after Rui.
    if (ContextLength == 0)
    {
        if (const auto Info = Model.GetInfo())
        {
            ContextLength = Info->ContextLength;
        }
    }

    History.push_back({MessageRole::User, std::string(Input)});

    std::string Reply;
    const GenerationResult Result = Model.Generate(
        BuildContext(History, ContextLength),
        [&](std::string_view Token)
        {
            Reply.append(Token);
            OnToken(Token);
        },
        Cancel);

    // Keep a partly shown reply if the user cancelled. Otherwise forget a
    // question that got no answer.
    if (Result.Succeeded || (Result.Cancelled && !Reply.empty()))
    {
        History.push_back({MessageRole::Assistant, std::move(Reply)});
    }
    else
    {
        History.pop_back();
    }
    return Result;
}

void AgentLoop::Clear()
{
    History.clear();
}

const std::vector<ChatMessage>& AgentLoop::GetHistory() const
{
    return History;
}

}

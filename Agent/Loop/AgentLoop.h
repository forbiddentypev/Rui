#pragma once

#include <PCH/PCH.h>

#include <Models/Models.h>

namespace Rui
{

class AgentLoop
{
public:
    explicit AgentLoop(ModelClient& ActiveModel);

    GenerationResult Respond(std::string_view Input,
                             const TokenCallback& OnToken,
                             const std::atomic<bool>& Cancel);
    void Clear();
    const std::vector<ChatMessage>& GetHistory() const;

private:
    ModelClient& Model;
    std::vector<ChatMessage> History;
    std::size_t ContextLength = 0;
};

}

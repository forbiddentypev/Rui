#pragma once

#include <PCH/PCH.h>

#include <Chats/Chats.h>
#include <Models/Models.h>

namespace Rui
{

class AgentLoop
{
public:
    using ErrorCallback = std::function<void(std::string_view)>;

    AgentLoop(ModelClient& ActiveModel, ChatSessionManager& Chats, ErrorCallback OnError = {});

    // Starts a fresh conversation. Any previous chat stays saved on disk.
    void StartNewChat();
    bool OpenChat(std::string_view Id, std::string& Error);

    GenerationResult Respond(std::string_view Input,
                             const TokenCallback& OnToken,
                             const std::atomic<bool>& Cancel);
    const std::vector<ChatMessage>& GetHistory() const;
    const std::string& GetChatId() const;

private:
    void SaveMessage(const ChatMessage& Message);

    ModelClient& Model;
    ChatSessionManager& Chats;
    ErrorCallback ReportError;
    std::string ActiveId;
    std::vector<ChatMessage> History;
    std::size_t ContextLength = 0;
};

}

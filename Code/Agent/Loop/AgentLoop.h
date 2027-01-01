#pragma once

#include <PCH/PCH.h>

#include <Chats/Chats.h>
#include <Models/Models.h>
#include <Personality/Personality.h>
#include <Skills/Skills.h>
#include <Tools/Tools.h>
#include <Memory/Memory.h>

namespace Wryden
{

enum class AgentProgress
{
    Preparing,
    WaitingForModel,
    Responding,
    Completed,
    Failed,
    Cancelled
};

class AgentLoop
{
public:
    using ErrorCallback = std::function<void(std::string_view)>;
    using ProgressCallback = std::function<void(AgentProgress)>;

    AgentLoop(ModelClient& ActiveModel, ChatSessionManager& Chats, ErrorCallback OnError = {});

    // Starts a fresh conversation. Any previous chat stays saved on disk.
    void StartNewChat();
    bool OpenChat(std::string_view Id, std::string& Error);

    GenerationResult Respond(std::string_view Input,
                             const TokenCallback& OnToken,
                             const std::atomic<bool>& Cancel,
                             const ProgressCallback& OnProgress = {});
    const std::vector<ChatMessage>& GetHistory() const;
    const std::string& GetChatId() const;
    void SetPersonalityInstructions(std::string Instructions);
    void SetSkillInstructions(std::string Instructions);
    void SetToolRegistry(ToolRegistry* Registry);
    void SetMemoryStore(MemoryStore* Store);

private:
    void SaveMessage(const ChatMessage& Message);

    ModelClient& Model;
    ChatSessionManager& Chats;
    ErrorCallback ReportError;
    std::string ActiveId;
    std::vector<ChatMessage> History;
    std::size_t ContextLength = 0;
    std::string PersonalityInstructions;
    std::string SkillInstructions;
    ToolRegistry* Tools = nullptr;
    MemoryStore* Memories = nullptr;
};

}

#pragma once

#include <PCH/PCH.h>

#include <Chats/Chats.h>
#include <Core/Core.h>
#include <Memory/Memory.h>
#include <Models/Models.h>
#include <Permissions/Permissions.h>
#include <Personality/Personality.h>
#include <Skills/Skills.h>
#include <Tools/Tools.h>

namespace Wryden
{

class AgentLoop;

enum class ApplicationStatus
{
    Ready,
    Generating,
    Cancelled,
    Failed
};

class ApplicationOperation
{
public:
    ApplicationOperation() = default;
    ApplicationOperation(std::shared_future<GenerationResult> Future,
                         std::shared_ptr<std::atomic<bool>> CancelFlag);
    bool Valid() const;
    GenerationResult Wait() const;
    void Cancel();

private:
    std::shared_future<GenerationResult> Future;
    std::shared_ptr<std::atomic<bool>> CancelFlag;
};

struct ApplicationInfo
{
    std::string Identity = "com.artnae.wryden";
    std::string Name = "Wryden";
};

class WrydenApplication
{
public:
    WrydenApplication(DataDirectory Storage, std::string ModelUrl);
    ~WrydenApplication();

    bool Initialize(std::string& Error);
    void StartNewChat();
    bool OpenChat(std::string_view Id, std::string& Error);
    ApplicationOperation Submit(std::string_view Message,
                                const TokenCallback& OnToken,
                                const std::function<void(AgentProgress)>& OnProgress = {});
    ApplicationOperation Submit(std::string_view Message,
                                const TokenCallback& OnToken,
                                const std::atomic<bool>& Cancel,
                                const std::function<void(AgentProgress)>& OnProgress = {});
    std::vector<ChatMessage> GetHistory() const;
    std::vector<ChatSummary> ListChats(std::string& Error) const;
    bool DeleteChat(std::string_view Id, std::string& Error);
    ApplicationStatus GetStatus() const;
    ApplicationInfo GetInfo() const;
    std::optional<ModelInfo> GetModelInfo() const;
    const DataDirectory& GetStorage() const;

private:
    DataDirectory Storage;
    std::string ModelUrl;
    std::unique_ptr<ModelClient> Model;
    std::unique_ptr<ChatSessionManager> Chats;
    std::unique_ptr<AgentLoop> Agent;
    std::unique_ptr<MemoryStore> Memories;
    std::unique_ptr<PersonalityProfile> Personality;
    std::unique_ptr<PermissionPolicy> Permissions;
    std::unique_ptr<ToolRegistry> Tools;
    std::unique_ptr<SkillLoader> Skills;
    mutable std::mutex OperationMutex;
    ApplicationStatus Status = ApplicationStatus::Ready;
};

}

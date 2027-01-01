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
#include <Projects/Projects.h>

namespace Wryden
{

class AgentLoop;

enum class ApplicationStatus
{
    Uninitialised,
    Initialising,
    Ready,
    Generating,
    WaitingForModel,
    AwaitingApproval,
    Cancelling,
    Cancelled,
    Failed,
    ShuttingDown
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
    std::string GetActiveChatId() const;
    std::vector<ChatSummary> ListChats(std::string& Error) const;
    bool DeleteChat(std::string_view Id, std::string& Error);
    ApplicationStatus GetStatus() const;
    bool IsOperationRunning() const;
    void Shutdown();
    ApplicationInfo GetInfo() const;
    std::optional<ModelInfo> GetModelInfo() const;
    const DataDirectory& GetStorage() const;
    std::vector<MemoryEntry> ListMemories(std::string& Error) const;
    std::vector<MemoryEntry> SearchMemories(std::string_view Query,
                                             std::size_t Maximum,
                                             std::string& Error) const;
    bool AddMemory(const MemoryEntry& Entry, std::string& Error);
    bool UpdateMemory(std::string_view Id, const MemoryEntry& Entry, std::string& Error);
    bool DeleteMemory(std::string_view Id, std::string& Error);
    std::vector<PersonalityProfileEntry> ListPersonalityProfiles(std::string& Error) const;
    bool GetPersonalityProfile(std::string_view Id,
                               PersonalityProfileEntry& Profile,
                               std::string& Error) const;
    bool CreatePersonalityProfile(const PersonalityProfileEntry& Profile, std::string& Error);
    bool UpdatePersonalityProfile(std::string_view Id,
                                  const PersonalityProfileEntry& Profile,
                                  std::string& Error);
    bool DeletePersonalityProfile(std::string_view Id, std::string& Error);
    bool SelectPersonalityProfile(std::string_view Id, std::string& Error);
    std::vector<ToolDefinition> ListTools() const;
    ToolResult ExecuteTool(std::string_view Name,
                           std::string_view Input,
                           std::string& Error) const;
    std::vector<SkillMetadata> DiscoverSkills(std::string& Error) const;
    bool ActivateSkill(std::string_view Name, std::string& Instructions, std::string& Error);
    void DeactivateSkill();
    PermissionDecision GetPermission(std::string_view Operation) const;
    bool SetPermission(std::string_view Operation,
                       PermissionDecision Decision,
                       std::string& Error);
    void SetApprovalHandler(PermissionApprovalHandler Handler);
    std::vector<ProjectEntry> ListProjects(std::string& Error) const;
    bool CreateProject(const ProjectEntry& Project, std::string& Error);
    bool UpdateProject(std::string_view Id,
                       const ProjectEntry& Project,
                       std::string& Error);
    bool DeleteProject(std::string_view Id, std::string& Error);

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
    std::unique_ptr<ProjectStore> Projects;
    mutable std::mutex OperationMutex;
    ApplicationStatus Status = ApplicationStatus::Uninitialised;
    bool OperationRunning = false;
};

}

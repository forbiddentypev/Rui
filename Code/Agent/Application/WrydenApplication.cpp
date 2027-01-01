#include <PCH/PCH.h>

#include <Agent/Agent.h>
#include "Agent/Application/WrydenApplication.h"

#include <Models/LlamaCpp/LlamaCppClient.h>

namespace Wryden
{

ApplicationOperation::ApplicationOperation(std::shared_future<GenerationResult> Future,
                                           std::shared_ptr<std::atomic<bool>> CancelFlag)
    : Future(std::move(Future)), CancelFlag(std::move(CancelFlag))
{
}

bool ApplicationOperation::Valid() const { return Future.valid(); }

GenerationResult ApplicationOperation::Wait() const
{
    if (!Future.valid())
    {
        return {false, false, "Operation was not started."};
    }
    return Future.get();
}

void ApplicationOperation::Cancel()
{
    if (CancelFlag)
    {
        CancelFlag->store(true);
    }
}

WrydenApplication::WrydenApplication(DataDirectory Storage, std::string ModelUrl)
    : Storage(std::move(Storage)), ModelUrl(std::move(ModelUrl))
{
}

WrydenApplication::~WrydenApplication() = default;

bool WrydenApplication::Initialize(std::string& Error)
{
    {
        std::lock_guard<std::mutex> Lock(OperationMutex);
        Status = ApplicationStatus::Initialising;
    }
    if (!Storage.CreateDirectories(Error))
    {
        return false;
    }
    Model = std::make_unique<LlamaCppClient>(ModelUrl);
    Chats = std::make_unique<ChatSessionManager>(Storage.Data());
    Memories = std::make_unique<MemoryStore>(Storage.Memory());
    Personality = std::make_unique<PersonalityProfile>(Storage.Config());
    Permissions = std::make_unique<PermissionPolicy>(Storage.Config() / "permissions.json");
    Tools = std::make_unique<ToolRegistry>(*Permissions);
    Skills = std::make_unique<SkillLoader>(Storage.Skills());
    Projects = std::make_unique<ProjectStore>(Storage.Data());

    std::string Instructions;
    if (!Personality->Load(Instructions, Error))
    {
        return false;
    }
    if (!Permissions->Load(Error))
    {
        return false;
    }

    Agent = std::make_unique<AgentLoop>(*Model, *Chats,
                                        [](std::string_view) {});
    Agent->SetPersonalityInstructions(std::move(Instructions));
    Agent->SetToolRegistry(Tools.get());
    Agent->SetMemoryStore(Memories.get());
    {
        std::lock_guard<std::mutex> Lock(OperationMutex);
        Status = ApplicationStatus::Ready;
    }
    return true;
}

void WrydenApplication::StartNewChat()
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    if (Agent)
    {
        Agent->StartNewChat();
    }
    Status = ApplicationStatus::Ready;
}

bool WrydenApplication::OpenChat(std::string_view Id, std::string& Error)
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Agent && Agent->OpenChat(Id, Error);
}

ApplicationOperation WrydenApplication::Submit(std::string_view Message,
                                               const TokenCallback& OnToken,
                                               const std::function<void(AgentProgress)>& OnProgress)
{
    auto CancelFlag = std::make_shared<std::atomic<bool>>(false);
    {
        std::lock_guard<std::mutex> Lock(OperationMutex);
        if (OperationRunning)
        {
            return ApplicationOperation();
        }
        if (!Agent)
        {
            Status = ApplicationStatus::Failed;
            return ApplicationOperation();
        }
        OperationRunning = true;
        Status = ApplicationStatus::Generating;
    }
    std::shared_future<GenerationResult> Future =
        std::async(std::launch::async,
                   [this, Message = std::string(Message), OnToken, OnProgress, CancelFlag]() mutable
                   {
                       const GenerationResult Result = Agent->Respond(
                           Message, OnToken, *CancelFlag, OnProgress);
                       {
                           std::lock_guard<std::mutex> Lock(OperationMutex);
                           OperationRunning = false;
                           Status = Result.Succeeded ? ApplicationStatus::Ready
                                  : Result.Cancelled ? ApplicationStatus::Cancelled
                                                     : ApplicationStatus::Failed;
                       }
                       return Result;
                   }).share();
    return ApplicationOperation(std::move(Future), std::move(CancelFlag));
}

ApplicationOperation WrydenApplication::Submit(std::string_view Message,
                                               const TokenCallback& OnToken,
                                               const std::atomic<bool>& Cancel,
                                               const std::function<void(AgentProgress)>& OnProgress)
{
    auto CancelFlag = std::make_shared<std::atomic<bool>>(Cancel.load());
    {
        std::lock_guard<std::mutex> Lock(OperationMutex);
        if (OperationRunning)
        {
            return ApplicationOperation();
        }
        if (!Agent)
        {
            Status = ApplicationStatus::Failed;
            return ApplicationOperation();
        }
        OperationRunning = true;
        Status = ApplicationStatus::Generating;
    }
    std::shared_future<GenerationResult> Future =
        std::async(std::launch::async,
                   [this, Message = std::string(Message), OnToken, OnProgress, CancelFlag]() mutable
                   {
                       const GenerationResult Result =
                           Agent->Respond(Message, OnToken, *CancelFlag, OnProgress);
                       {
                           std::lock_guard<std::mutex> Lock(OperationMutex);
                           OperationRunning = false;
                           Status = Result.Succeeded ? ApplicationStatus::Ready
                                  : Result.Cancelled ? ApplicationStatus::Cancelled
                                                     : ApplicationStatus::Failed;
                       }
                       return Result;
                   }).share();
    return ApplicationOperation(std::move(Future), CancelFlag);
}

std::vector<ChatMessage> WrydenApplication::GetHistory() const
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Agent ? Agent->GetHistory() : std::vector<ChatMessage>{};
}

std::string WrydenApplication::GetActiveChatId() const
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Agent ? Agent->GetChatId() : std::string{};
}

std::vector<ChatSummary> WrydenApplication::ListChats(std::string& Error) const
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Chats ? Chats->List(Error) : std::vector<ChatSummary>{};
}

bool WrydenApplication::DeleteChat(std::string_view Id, std::string& Error)
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Chats && Chats->Delete(Id, Error);
}

ApplicationStatus WrydenApplication::GetStatus() const
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Status;
}

bool WrydenApplication::IsOperationRunning() const
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return OperationRunning;
}

void WrydenApplication::Shutdown()
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    Status = ApplicationStatus::ShuttingDown;
}

ApplicationInfo WrydenApplication::GetInfo() const
{
    return {};
}

std::optional<ModelInfo> WrydenApplication::GetModelInfo() const
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Model ? Model->GetInfo() : std::optional<ModelInfo>{};
}

const DataDirectory& WrydenApplication::GetStorage() const
{
    return Storage;
}

std::vector<MemoryEntry> WrydenApplication::ListMemories(std::string& Error) const
{
    return Memories ? Memories->List(Error) : std::vector<MemoryEntry>{};
}

std::vector<MemoryEntry> WrydenApplication::SearchMemories(std::string_view Query,
                                                            std::size_t Maximum,
                                                            std::string& Error) const
{
    return Memories ? Memories->Retrieve(Query, Maximum, Error)
                    : std::vector<MemoryEntry>{};
}

bool WrydenApplication::AddMemory(const MemoryEntry& Entry, std::string& Error)
{
    return Memories && Memories->Add(Entry, Error);
}

bool WrydenApplication::UpdateMemory(std::string_view Id,
                                     const MemoryEntry& Entry,
                                     std::string& Error)
{
    return Memories && Memories->Update(Id, Entry, Error);
}

bool WrydenApplication::DeleteMemory(std::string_view Id, std::string& Error)
{
    return Memories && Memories->Delete(Id, Error);
}

std::vector<PersonalityProfileEntry> WrydenApplication::ListPersonalityProfiles(
    std::string& Error) const
{
    return Personality ? Personality->List(Error)
                       : std::vector<PersonalityProfileEntry>{};
}

bool WrydenApplication::GetPersonalityProfile(std::string_view Id,
                                               PersonalityProfileEntry& Profile,
                                               std::string& Error) const
{
    return Personality && Personality->Get(Id, Profile, Error);
}

bool WrydenApplication::CreatePersonalityProfile(const PersonalityProfileEntry& Profile,
                                                  std::string& Error)
{
    return Personality && Personality->Create(Profile, Error);
}

bool WrydenApplication::UpdatePersonalityProfile(
    std::string_view Id,
    const PersonalityProfileEntry& Profile,
    std::string& Error)
{
    if (!Personality || !Personality->Update(Id, Profile, Error))
    {
        return false;
    }
    std::string Instructions;
    if (!Personality->Load(Instructions, Error))
    {
        return false;
    }
    if (Agent)
    {
        Agent->SetPersonalityInstructions(std::move(Instructions));
    }
    return true;
}

bool WrydenApplication::DeletePersonalityProfile(std::string_view Id, std::string& Error)
{
    if (!Personality || !Personality->Delete(Id, Error))
    {
        return false;
    }
    std::string Instructions;
    if (!Personality->Load(Instructions, Error))
    {
        return false;
    }
    if (Agent)
    {
        Agent->SetPersonalityInstructions(std::move(Instructions));
    }
    return true;
}

bool WrydenApplication::SelectPersonalityProfile(std::string_view Id, std::string& Error)
{
    if (!Personality || !Personality->Select(Id, Error))
    {
        return false;
    }
    std::string Instructions;
    if (!Personality->Load(Instructions, Error))
    {
        return false;
    }
    if (Agent)
    {
        Agent->SetPersonalityInstructions(std::move(Instructions));
    }
    return true;
}

std::vector<ToolDefinition> WrydenApplication::ListTools() const
{
    return Tools ? Tools->List() : std::vector<ToolDefinition>{};
}

ToolResult WrydenApplication::ExecuteTool(std::string_view Name,
                                           std::string_view Input,
                                           std::string& Error) const
{
    return Tools ? Tools->Execute(Name, Input, Error) : ToolResult{};
}

std::vector<SkillMetadata> WrydenApplication::DiscoverSkills(std::string& Error) const
{
    return Skills ? Skills->Discover(Error) : std::vector<SkillMetadata>{};
}

bool WrydenApplication::ActivateSkill(std::string_view Name,
                                      std::string& Instructions,
                                      std::string& Error)
{
    if (!Skills || !Skills->Activate(Name, Instructions, Error))
    {
        return false;
    }
    if (Agent)
    {
        Agent->SetSkillInstructions(Instructions);
    }
    return true;
}

void WrydenApplication::DeactivateSkill()
{
    if (Skills)
    {
        Skills->Deactivate();
    }
    if (Agent)
    {
        Agent->SetSkillInstructions({});
    }
}

PermissionDecision WrydenApplication::GetPermission(std::string_view Operation) const
{
    return Permissions ? Permissions->Decide(Operation) : PermissionDecision::Ask;
}

bool WrydenApplication::SetPermission(std::string_view Operation,
                                      PermissionDecision Decision,
                                      std::string& Error)
{
    return Permissions && Permissions->Set(Operation, Decision, Error);
}

void WrydenApplication::SetApprovalHandler(PermissionApprovalHandler Handler)
{
    if (Permissions)
    {
        Permissions->SetApprovalHandler(std::move(Handler));
    }
}

std::vector<ProjectEntry> WrydenApplication::ListProjects(std::string& Error) const
{
    return Projects ? Projects->List(Error) : std::vector<ProjectEntry>{};
}

bool WrydenApplication::CreateProject(const ProjectEntry& Project, std::string& Error)
{
    return Projects && Projects->Create(Project, Error);
}

bool WrydenApplication::UpdateProject(std::string_view Id,
                                      const ProjectEntry& Project,
                                      std::string& Error)
{
    return Projects && Projects->Update(Id, Project, Error);
}

bool WrydenApplication::DeleteProject(std::string_view Id, std::string& Error)
{
    return Projects && Projects->Delete(Id, Error);
}

}

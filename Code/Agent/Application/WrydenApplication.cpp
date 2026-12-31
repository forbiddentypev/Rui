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
        Status = ApplicationStatus::Generating;
    }
    std::shared_future<GenerationResult> Future =
        std::async(std::launch::async,
                   [this, Message = std::string(Message), OnToken, OnProgress, CancelFlag]() mutable
                   {
                       std::lock_guard<std::mutex> Lock(OperationMutex);
                       if (!Agent)
                       {
                           return GenerationResult{false, false, "Wryden is not initialized."};
                       }
                       const GenerationResult Result = Agent->Respond(
                           Message, OnToken, *CancelFlag, OnProgress);
                       Status = Result.Succeeded ? ApplicationStatus::Ready
                              : Result.Cancelled ? ApplicationStatus::Cancelled
                                                 : ApplicationStatus::Failed;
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
    std::shared_future<GenerationResult> Future =
        std::async(std::launch::async,
                   [this, Message = std::string(Message), OnToken, OnProgress, &Cancel]() mutable
                   {
                       std::lock_guard<std::mutex> Lock(OperationMutex);
                       if (!Agent)
                       {
                           return GenerationResult{false, false, "Wryden is not initialized."};
                       }
                       const GenerationResult Result = Agent->Respond(Message, OnToken, Cancel, OnProgress);
                       Status = Result.Succeeded ? ApplicationStatus::Ready
                              : Result.Cancelled ? ApplicationStatus::Cancelled
                                                 : ApplicationStatus::Failed;
                       return Result;
                   }).share();
    return ApplicationOperation(std::move(Future), CancelFlag);
}

std::vector<ChatMessage> WrydenApplication::GetHistory() const
{
    std::lock_guard<std::mutex> Lock(OperationMutex);
    return Agent ? Agent->GetHistory() : std::vector<ChatMessage>{};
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

}

#include <PCH/PCH.h>

#include <Core/Core.h>
#include <Models/Models.h>

#include "Agent/Context/ContextBuilder.h"
#include "Agent/Loop/AgentLoop.h"

namespace Wryden
{

AgentLoop::AgentLoop(ModelClient& ActiveModel, ChatSessionManager& Chats, ErrorCallback OnError)
    : Model(ActiveModel), Chats(Chats), ReportError(std::move(OnError))
{
    StartNewChat();
}

void AgentLoop::StartNewChat()
{
    ActiveId = Chats.CreateId();
    History.clear();
}

bool AgentLoop::OpenChat(std::string_view Id, std::string& Error)
{
    Error.clear();
    std::vector<ChatMessage> Loaded = Chats.Load(Id, Error);
    if (!Error.empty())
    {
        return false;
    }
    ActiveId = std::string(Id);
    History = std::move(Loaded);
    return true;
}

void AgentLoop::SaveMessage(const ChatMessage& Message)
{
    std::string Error;
    if (!Chats.GetStorage().Append(ActiveId, Message, Error) && ReportError)
    {
        ReportError("Could not save chat: " + Error);
    }
}

GenerationResult AgentLoop::Respond(std::string_view Input,
                                    const TokenCallback& OnToken,
                                    const std::atomic<bool>& Cancel,
                                    const ProgressCallback& OnProgress)
{
    if (OnProgress)
    {
        OnProgress(AgentProgress::Preparing);
    }

    // Asked again until known, because the server may start after Wryden.
    if (ContextLength == 0)
    {
        if (const auto Info = Model.GetInfo())
        {
            ContextLength = Info->ContextLength;
        }
    }

    // Persist before generating, so an abrupt stop still keeps the question.
    const ChatMessage Question{MessageRole::User, std::string(Input)};
    SaveMessage(Question);
    History.push_back(Question);
    std::vector<ChatMessage> WithInstructions = History;
    if (!PersonalityInstructions.empty())
    {
        WithInstructions.insert(WithInstructions.begin(),
                                {MessageRole::System, "Personality: " + PersonalityInstructions});
    }
    if (!SkillInstructions.empty())
    {
        WithInstructions.insert(WithInstructions.begin(),
                                {MessageRole::System, "Skills:\n" + SkillInstructions});
    }
    if (Memories)
    {
        std::string MemoryError;
        const auto Relevant = Memories->Retrieve(Input, 5, MemoryError);
        if (MemoryError.empty() && !Relevant.empty())
        {
            std::string MemoryText = "Relevant memories:\n";
            for (const MemoryEntry& Entry : Relevant)
            {
                MemoryText += "- " + Entry.Text + '\n';
            }
            WithInstructions.insert(WithInstructions.begin(),
                                    {MessageRole::System, std::move(MemoryText)});
        }
    }
    const std::vector<ChatMessage> Context = BuildContext(WithInstructions, ContextLength);
    if (OnProgress)
    {
        OnProgress(AgentProgress::WaitingForModel);
    }

    std::string Reply;
    bool FirstToken = true;
    const GenerationResult Result = Model.Generate(
        Context,
        [&](std::string_view Token)
        {
            if (FirstToken)
            {
                FirstToken = false;
                if (OnProgress)
                {
                    OnProgress(AgentProgress::Responding);
                }
            }
            Reply.append(Token);
            OnToken(Token);
        },
        Cancel);

    // Keep a partly shown reply if the user cancelled. Otherwise forget a
    // question that got no answer.
    if (Result.Succeeded || (Result.Cancelled && !Reply.empty()))
    {
        const ChatMessage Answer{MessageRole::Assistant, std::move(Reply)};
        History.push_back(Answer);
        SaveMessage(Answer);
    }
    else
    {
        History.pop_back();
    }
    if (OnProgress)
    {
        OnProgress(Result.Succeeded ? AgentProgress::Completed
                                   : Result.Cancelled ? AgentProgress::Cancelled : AgentProgress::Failed);
    }
    return Result;
}

const std::vector<ChatMessage>& AgentLoop::GetHistory() const
{
    return History;
}

const std::string& AgentLoop::GetChatId() const
{
    return ActiveId;
}

void AgentLoop::SetPersonalityInstructions(std::string Instructions)
{
    PersonalityInstructions = std::move(Instructions);
}

void AgentLoop::SetSkillInstructions(std::string Instructions)
{
    SkillInstructions = std::move(Instructions);
}

void AgentLoop::SetToolRegistry(ToolRegistry* Registry)
{
    Tools = Registry;
}

void AgentLoop::SetMemoryStore(MemoryStore* Store)
{
    Memories = Store;
}

}

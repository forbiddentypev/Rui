#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Chats/Sessions/ChatSessions.h"

namespace Wryden
{

namespace
{

constexpr std::size_t PreviewLimit = 60;

std::string FormatDate(std::string_view Id)
{
    if (Id.size() >= 15)
    {
        bool Digits = true;
        for (const char Character : Id.substr(0, 8))
        {
            if (Character < '0' || Character > '9')
            {
                Digits = false;
                break;
            }
        }
        if (Digits && Id[8] == '-')
        {
            return std::string(Id.substr(0, 4)) + "-" +
                   std::string(Id.substr(4, 2)) + "-" +
                   std::string(Id.substr(6, 2)) + " " +
                   std::string(Id.substr(9, 2)) + ":" +
                   std::string(Id.substr(11, 2)) + ":" +
                   std::string(Id.substr(13, 2));
        }
    }
    return std::string(Id);
}

std::string ShortenOneLine(std::string_view Text)
{
    std::string Line = SanitizeChatText(Text);
    if (Line.size() <= PreviewLimit)
    {
        return Line;
    }
    std::size_t Cut = PreviewLimit;
    // Do not cut in the middle of a UTF-8 character.
    while (Cut > 0 && (static_cast<unsigned char>(Line[Cut]) & 0xC0) == 0x80)
    {
        --Cut;
    }
    Line.resize(Cut);
    Line += "...";
    return Line;
}

std::vector<ChatMessage> DropUnanswered(const std::vector<ChatMessage>& Raw)
{
    std::vector<ChatMessage> Clean;
    for (std::size_t Index = 0; Index < Raw.size();)
    {
        const ChatMessage& Current = Raw[Index];
        if (Current.Role == MessageRole::System)
        {
            Clean.push_back(Current);
            ++Index;
        }
        else if (Current.Role == MessageRole::User)
        {
            if (Index + 1 < Raw.size() && Raw[Index + 1].Role == MessageRole::Assistant)
            {
                Clean.push_back(Current);
                Clean.push_back(Raw[Index + 1]);
                Index += 2;
            }
            else
            {
                ++Index;
            }
        }
        else
        {
            ++Index;
        }
    }
    return Clean;
}

}

std::string SanitizeChatText(std::string_view Text)
{
    std::string Clean;
    Clean.reserve(Text.size());
    for (const char Character : Text)
    {
        const auto Byte = static_cast<unsigned char>(Character);
        if (Byte >= 0x20 && Byte != 0x7F)
        {
            Clean.push_back(Character);
        }
    }
    return Clean;
}

ChatSessionManager::ChatSessionManager(std::filesystem::path DataDirectory)
    : Storage(std::move(DataDirectory) / "Chats")
{
}

bool ChatSessionManager::WasIssued(std::string_view Id) const
{
    for (const std::string& Issued : IssuedIds)
    {
        if (Issued == Id)
        {
            return true;
        }
    }
    return false;
}

std::string ChatSessionManager::CreateId()
{
    const std::time_t Now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    const std::tm* Local = std::localtime(&Now);
    char Stamp[32] = {};
    if (Local != nullptr)
    {
        std::strftime(Stamp, sizeof(Stamp), "%Y%m%d-%H%M%S", Local);
    }
    const std::string Base = Stamp[0] != '\0' ? std::string(Stamp) : "00000000-000000";

    std::string Candidate = Base;
    for (unsigned int Suffix = 1; Storage.Exists(Candidate) || WasIssued(Candidate); ++Suffix)
    {
        Candidate = Base + "-" + std::to_string(Suffix);
    }
    IssuedIds.push_back(Candidate);
    return Candidate;
}

std::vector<ChatSummary> ChatSessionManager::List(std::string& Error) const
{
    Error.clear();
    std::vector<ChatSummary> Summaries;
    std::error_code Code;
    if (!std::filesystem::exists(Storage.GetDirectory(), Code))
    {
        return Summaries;
    }
    for (const auto& Entry : std::filesystem::directory_iterator(Storage.GetDirectory(), Code))
    {
        if (Code)
        {
            Error = "Could not read saved chats: " + Code.message();
            return Summaries;
        }
        if (!Entry.is_regular_file(Code) || Entry.path().extension() != ".jsonl")
        {
            continue;
        }
        const std::string Id = Entry.path().stem().string();
        if (!ChatStorage::IsValidId(Id))
        {
            continue;
        }
        std::string LoadError;
        const auto Messages = Storage.Load(Id, LoadError);
        std::string Preview = "(empty)";
        for (const ChatMessage& Message : Messages)
        {
            if (Message.Role == MessageRole::User)
            {
                Preview = ShortenOneLine(Message.Content);
                if (Preview.empty())
                {
                    Preview = "(empty)";
                }
                break;
            }
        }
        Summaries.push_back({Id, FormatDate(Id), Preview});
    }
    if (Code)
    {
        Error = "Could not read saved chats: " + Code.message();
        return Summaries;
    }
    // Ids begin with the local date and time, so descending order is newest first.
    std::sort(Summaries.begin(), Summaries.end(),
              [](const ChatSummary& Left, const ChatSummary& Right) { return Left.Id > Right.Id; });
    return Summaries;
}

std::vector<ChatMessage> ChatSessionManager::Load(std::string_view Id, std::string& Error) const
{
    Error.clear();
    return DropUnanswered(Storage.Load(Id, Error));
}

bool ChatSessionManager::Delete(std::string_view Id, std::string& Error)
{
    Error.clear();
    if (!Storage.Delete(Id, Error))
    {
        return false;
    }
    for (auto It = IssuedIds.begin(); It != IssuedIds.end(); ++It)
    {
        if (*It == Id)
        {
            IssuedIds.erase(It);
            break;
        }
    }
    return true;
}

ChatStorage& ChatSessionManager::GetStorage()
{
    return Storage;
}

const ChatStorage& ChatSessionManager::GetStorage() const
{
    return Storage;
}

}

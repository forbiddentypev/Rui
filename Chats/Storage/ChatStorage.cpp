#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Chats/Storage/ChatStorage.h"

#include <nlohmann/json.hpp>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace Rui
{

namespace
{

std::string_view ToRoleName(MessageRole Role)
{
    switch (Role)
    {
    case MessageRole::System:
        return "system";
    case MessageRole::User:
        return "user";
    case MessageRole::Assistant:
        return "assistant";
    }
    return "user";
}

MessageRole FromRoleName(std::string_view Name)
{
    if (Name == "system")
    {
        return MessageRole::System;
    }
    if (Name == "assistant")
    {
        return MessageRole::Assistant;
    }
    return MessageRole::User;
}

std::filesystem::path ChatFilePath(const std::filesystem::path& Directory, std::string_view Id)
{
    return Directory / (std::string(Id) + ".jsonl");
}

}

ChatStorage::ChatStorage(std::filesystem::path ChatsDirectory)
    : Directory(std::move(ChatsDirectory))
{
}

bool ChatStorage::IsValidId(std::string_view Id)
{
    if (Id.empty() || Id.size() > 64)
    {
        return false;
    }
    for (const char Character : Id)
    {
        const bool Allowed = (Character >= '0' && Character <= '9') ||
                             (Character >= 'a' && Character <= 'z') ||
                             (Character >= 'A' && Character <= 'Z') ||
                             Character == '-' || Character == '_';
        if (!Allowed)
        {
            return false;
        }
    }
    return true;
}

const std::filesystem::path& ChatStorage::GetDirectory() const
{
    return Directory;
}

bool ChatStorage::EnsureDirectory(std::string& Error) const
{
    std::error_code Code;
    std::filesystem::path Current;
    for (const auto& Part : Directory)
    {
        if (Part.empty())
        {
            continue;
        }
        Current /= Part;
        if (!std::filesystem::exists(Current, Code))
        {
            std::filesystem::create_directory(Current, Code);
            if (Code)
            {
                Error = "Could not create " + Current.string() + ": " + Code.message();
                return false;
            }
            // Restrict every directory we create to its owner.
            std::filesystem::permissions(Current, std::filesystem::perms::owner_all,
                                         std::filesystem::perm_options::replace, Code);
            if (Code)
            {
                Error = "Could not protect " + Current.string() + ": " + Code.message();
                return false;
            }
        }
    }
    std::filesystem::permissions(Directory, std::filesystem::perms::owner_all,
                                 std::filesystem::perm_options::replace, Code);
    if (Code)
    {
        Error = "Could not protect " + Directory.string() + ": " + Code.message();
        return false;
    }
    return true;
}

bool ChatStorage::Exists(std::string_view Id) const
{
    if (!IsValidId(Id))
    {
        return false;
    }
    std::error_code Code;
    return std::filesystem::is_regular_file(ChatFilePath(Directory, Id), Code);
}

bool ChatStorage::Append(std::string_view Id, const ChatMessage& Message, std::string& Error)
{
    if (!IsValidId(Id))
    {
        Error = "Invalid chat id.";
        return false;
    }
    if (!EnsureDirectory(Error))
    {
        return false;
    }

    const auto Path = ChatFilePath(Directory, Id);
    int Flags = O_RDWR | O_CREAT | O_APPEND;
#ifdef O_CLOEXEC
    Flags |= O_CLOEXEC;
#endif
    const int File = ::open(Path.c_str(), Flags, 0600);
    if (File < 0)
    {
        Error = "Could not open " + Path.string() + ": " +
                std::error_code(errno, std::generic_category()).message();
        return false;
    }

    // A crash may have left a partial line without its final newline.
    bool NeedsNewline = false;
    struct stat Info {};
    if (::fstat(File, &Info) == 0 && Info.st_size > 0)
    {
        char Last = '\0';
        if (::pread(File, &Last, 1, Info.st_size - 1) == 1 && Last != '\n')
        {
            NeedsNewline = true;
        }
    }

    const nlohmann::json Json = {{"role", ToRoleName(Message.Role)},
                                 {"content", Message.Content}};
    std::string Data = Json.dump() + "\n";
    if (NeedsNewline)
    {
        Data.insert(Data.begin(), '\n');
    }

    bool Succeeded = true;
    std::size_t Offset = 0;
    while (Offset < Data.size())
    {
        const ssize_t Written = ::write(File, Data.data() + Offset, Data.size() - Offset);
        if (Written < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            Error = "Could not write " + Path.string() + ": " +
                    std::error_code(errno, std::generic_category()).message();
            Succeeded = false;
            break;
        }
        if (Written == 0)
        {
            Error = "Could not write " + Path.string() + ": no bytes written";
            Succeeded = false;
            break;
        }
        Offset += static_cast<std::size_t>(Written);
    }
    if (::close(File) < 0 && Succeeded)
    {
        Error = "Could not close " + Path.string() + ": " +
                std::error_code(errno, std::generic_category()).message();
        Succeeded = false;
    }
    return Succeeded;
}

std::vector<ChatMessage> ChatStorage::Load(std::string_view Id, std::string& Error) const
{
    std::vector<ChatMessage> Messages;
    if (!IsValidId(Id))
    {
        Error = "Invalid chat id.";
        return Messages;
    }

    std::ifstream File(ChatFilePath(Directory, Id), std::ios::binary);
    if (!File)
    {
        // No file yet means an empty chat.
        return Messages;
    }

    std::string Line;
    while (std::getline(File, Line))
    {
        if (Line.empty())
        {
            continue;
        }
        // Parse without exceptions and skip damaged or half-written lines.
        const auto Parsed = nlohmann::json::parse(Line, nullptr, false);
        if (Parsed.is_discarded() || !Parsed.is_object())
        {
            continue;
        }
        const auto Role = Parsed.find("role");
        const auto Content = Parsed.find("content");
        if (Role == Parsed.end() || Content == Parsed.end() ||
            !Role->is_string() || !Content->is_string())
        {
            continue;
        }
        Messages.push_back({FromRoleName(Role->get_ref<const std::string&>()),
                            Content->get<std::string>()});
    }
    return Messages;
}

bool ChatStorage::Delete(std::string_view Id, std::string& Error) const
{
    if (!IsValidId(Id))
    {
        Error = "Invalid chat id.";
        return false;
    }
    std::error_code Code;
    if (!std::filesystem::remove(ChatFilePath(Directory, Id), Code))
    {
        if (Code)
        {
            Error = "Could not delete chat: " + Code.message();
        }
        else
        {
            Error = "Chat not found.";
        }
        return false;
    }
    return true;
}

}

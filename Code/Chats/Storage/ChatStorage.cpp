#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Chats/Storage/ChatStorage.h"

#include <nlohmann/json.hpp>

namespace Wryden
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
    Error.clear();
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
    Error.clear();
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

    // A crash may have left a partial line without its final newline.
    bool NeedsNewline = false;
    std::ifstream Check(Path, std::ios::binary | std::ios::ate);
    if (Check)
    {
        const auto Size = static_cast<std::streamoff>(Check.tellg());
        if (Size > 0)
        {
            Check.seekg(Size - 1);
            char Last = '\0';
            if (Check.get(Last) && Last != '\n')
            {
                NeedsNewline = true;
            }
        }
    }

    std::ofstream File(Path, std::ios::binary | std::ios::app);
    if (!File)
    {
        Error = "Could not open " + Path.string();
        return false;
    }
    std::error_code Code;
    std::filesystem::permissions(Path,
                                 std::filesystem::perms::owner_read |
                                 std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::replace, Code);
    if (Code)
    {
        Error = "Could not protect " + Path.string() + ": " + Code.message();
        return false;
    }

    const nlohmann::json Json = {{"role", ToRoleName(Message.Role)},
                                 {"content", Message.Content}};
    File << (NeedsNewline ? "\n" : "") << Json.dump() << '\n' << std::flush;
    if (!File)
    {
        Error = "Could not write " + Path.string();
        return false;
    }
    return true;
}

std::vector<ChatMessage> ChatStorage::Load(std::string_view Id, std::string& Error) const
{
    Error.clear();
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
        const std::string& RoleName = Role->get_ref<const std::string&>();
        if (RoleName != "user" && RoleName != "assistant" && RoleName != "system")
        {
            continue;
        }
        Messages.push_back({FromRoleName(RoleName), Content->get<std::string>()});
    }
    return Messages;
}

bool ChatStorage::Delete(std::string_view Id, std::string& Error) const
{
    Error.clear();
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

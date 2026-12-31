#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

// One JSON object per line in <ChatsDirectory>/<Id>.jsonl.
class ChatStorage
{
public:
    explicit ChatStorage(std::filesystem::path ChatsDirectory);

    // Chat Ids are plain file names. Anything else is rejected.
    static bool IsValidId(std::string_view Id);

    const std::filesystem::path& GetDirectory() const;
    bool EnsureDirectory(std::string& Error) const;
    bool Exists(std::string_view Id) const;

    bool Append(std::string_view Id, const ChatMessage& Message, std::string& Error);
    std::vector<ChatMessage> Load(std::string_view Id, std::string& Error) const;
    bool Delete(std::string_view Id, std::string& Error) const;

private:
    std::filesystem::path Directory;
};

}

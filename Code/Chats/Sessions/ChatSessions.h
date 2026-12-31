#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Chats/Storage/ChatStorage.h"

namespace Wryden
{

struct ChatSummary
{
    std::string Id;
    std::string Date;
    std::string FirstMessage;
};

// Strips control characters from text read from disk before it is printed.
std::string SanitizeChatText(std::string_view Text);

class ChatSessionManager
{
public:
    explicit ChatSessionManager(std::filesystem::path DataDirectory);

    // Local date and time, with a suffix when a second is already taken.
    std::string CreateId();
    std::vector<ChatSummary> List(std::string& Error) const;
    std::vector<ChatMessage> Load(std::string_view Id, std::string& Error) const;
    bool Delete(std::string_view Id, std::string& Error);

    ChatStorage& GetStorage();
    const ChatStorage& GetStorage() const;

private:
    bool WasIssued(std::string_view Id) const;

    ChatStorage Storage;
    std::vector<std::string> IssuedIds;
};

}

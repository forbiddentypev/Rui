#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

// Drops the oldest messages that do not fit. System messages and the newest
// message are always kept. A context length of zero keeps everything.
std::vector<ChatMessage> BuildContext(const std::vector<ChatMessage>& History, std::size_t ContextLength);

}

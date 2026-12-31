#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

struct ModelInfo
{
    std::string Name;
    std::size_t ContextLength = 0; // In tokens. Zero means unknown.
};

struct GenerationResult
{
    bool Succeeded = false;
    bool Cancelled = false;
    std::string Error;
};

using TokenCallback = std::function<void(std::string_view)>;

// The contract every model adapter implements.
class ModelClient
{
public:
    virtual ~ModelClient() = default;

    // Returns nothing if the model cannot be reached.
    virtual std::optional<ModelInfo> GetInfo() = 0;

    // Streams the reply through OnToken until it ends or Cancel becomes true.
    virtual GenerationResult Generate(const std::vector<ChatMessage>& Messages,
                                      const TokenCallback& OnToken,
                                      const std::atomic<bool>& Cancel) = 0;
};

}

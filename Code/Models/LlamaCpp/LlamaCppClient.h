#pragma once

#include <PCH/PCH.h>

#include "Models/Interface/ModelClient.h"

namespace Wryden
{

// Adapter for a llama.cpp server (llama-server) reached over plain HTTP.
class LlamaCppClient : public ModelClient
{
public:
    explicit LlamaCppClient(std::string ServerUrl);

    std::optional<ModelInfo> GetInfo() override;
    GenerationResult Generate(const std::vector<ChatMessage>& Messages,
                              const TokenCallback& OnToken,
                              const std::atomic<bool>& Cancel) override;

private:
    std::string Url;
};

}

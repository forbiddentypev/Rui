#pragma once

#include <PCH/PCH.h>

#include "Models/Interface/ModelClient.h"

namespace Wryden
{

// Reads the server-sent events of an OpenAI-style chat completion stream.
class StreamParser
{
public:
    // Returns false if the stream is invalid. Chunks may split lines anywhere.
    bool Feed(std::string_view Chunk, const TokenCallback& OnToken);

    bool IsDone() const;
    const std::string& GetError() const;

private:
    bool ReadLine(std::string_view Line, const TokenCallback& OnToken);

    std::string Buffer;
    std::string Error;
    bool Done = false;
};

}

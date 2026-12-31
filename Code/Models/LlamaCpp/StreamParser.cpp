#include <PCH/PCH.h>

#include "Models/LlamaCpp/StreamParser.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

namespace
{

constexpr std::size_t MaximumLineBytes = 1024 * 1024;

}

bool StreamParser::Feed(std::string_view Chunk, const TokenCallback& OnToken)
{
    Buffer.append(Chunk);

    std::size_t Start = 0;
    for (std::size_t End = Buffer.find('\n'); End != std::string::npos; End = Buffer.find('\n', Start))
    {
        std::string_view Line(Buffer.data() + Start, End - Start);
        if (!Line.empty() && Line.back() == '\r')
        {
            Line.remove_suffix(1);
        }
        if (!ReadLine(Line, OnToken))
        {
            return false;
        }
        Start = End + 1;
    }
    Buffer.erase(0, Start);

    if (Buffer.size() > MaximumLineBytes)
    {
        Error = "The model server sent a line that is too long.";
        return false;
    }
    return true;
}

bool StreamParser::ReadLine(std::string_view Line, const TokenCallback& OnToken)
{
    constexpr std::string_view Prefix = "data: ";
    if (Done || !Line.starts_with(Prefix))
    {
        return true;
    }
    Line.remove_prefix(Prefix.size());
    if (Line == "[DONE]")
    {
        Done = true;
        return true;
    }

    const auto Event = nlohmann::json::parse(Line, nullptr, false);
    if (!Event.is_object())
    {
        Error = "The model server sent invalid data.";
        return false;
    }
    if (Event.contains("error"))
    {
        Error = "The model server reported an error.";
        const auto& Details = Event["error"];
        if (Details.is_object() && Details.contains("message") && Details["message"].is_string())
        {
            Error = Details["message"].get<std::string>();
        }
        return false;
    }

    if (!Event.contains("choices") || !Event["choices"].is_array() || Event["choices"].empty())
    {
        return true;
    }
    const auto& Choice = Event["choices"][0];
    if (!Choice.is_object() || !Choice.contains("delta") || !Choice["delta"].is_object())
    {
        return true;
    }
    const auto& Delta = Choice["delta"];
    if (Delta.contains("content") && Delta["content"].is_string())
    {
        OnToken(Delta["content"].get<std::string>());
    }
    return true;
}

bool StreamParser::IsDone() const
{
    return Done;
}

const std::string& StreamParser::GetError() const
{
    return Error;
}

}

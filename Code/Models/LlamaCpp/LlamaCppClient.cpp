#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Models/LlamaCpp/LlamaCppClient.h"
#include "Models/LlamaCpp/StreamParser.h"

#include <cpp-httplib/httplib.h>
#include <nlohmann/json.hpp>

namespace Wryden
{

namespace
{

constexpr std::size_t MaximumErrorBytes = 64 * 1024;

const char* GetRoleName(MessageRole Role)
{
    switch (Role)
    {
        case MessageRole::System: return "system";
        case MessageRole::User: return "user";
        case MessageRole::Assistant: return "assistant";
    }
    return "user";
}

std::string ReadErrorMessage(const std::string& Body, int Status)
{
    const auto Json = nlohmann::json::parse(Body, nullptr, false);
    if (Json.is_object() && Json.contains("error") && Json["error"].is_object())
    {
        const auto& Details = Json["error"];
        if (Details.contains("message") && Details["message"].is_string())
        {
            return Details["message"].get<std::string>();
        }
    }
    return "The model server returned HTTP status " + std::to_string(Status) + ".";
}

}

LlamaCppClient::LlamaCppClient(std::string ServerUrl)
    : Url(std::move(ServerUrl))
{
    while (!Url.empty() && Url.back() == '/')
    {
        Url.pop_back();
    }
}

std::optional<ModelInfo> LlamaCppClient::GetInfo()
{
    if (!Url.starts_with("http://"))
    {
        return std::nullopt;
    }
    httplib::Client Client(Url);
    Client.set_connection_timeout(std::chrono::seconds(2));
    Client.set_read_timeout(std::chrono::seconds(5));

    const auto Response = Client.Get("/props");
    if (!Response || Response->status != 200)
    {
        return std::nullopt;
    }
    const auto Json = nlohmann::json::parse(Response->body, nullptr, false);
    if (!Json.is_object())
    {
        return std::nullopt;
    }

    ModelInfo Info;
    if (Json.contains("model_path") && Json["model_path"].is_string())
    {
        const auto Path = Json["model_path"].get<std::string>();
        Info.Name = Path.substr(Path.find_last_of('/') + 1);
    }
    if (Json.contains("default_generation_settings") && Json["default_generation_settings"].is_object())
    {
        const auto& Settings = Json["default_generation_settings"];
        if (Settings.contains("n_ctx") && Settings["n_ctx"].is_number_unsigned())
        {
            Info.ContextLength = Settings["n_ctx"].get<std::size_t>();
        }
    }
    return Info;
}

GenerationResult LlamaCppClient::Generate(const std::vector<ChatMessage>& Messages,
                                          const TokenCallback& OnToken,
                                          const std::atomic<bool>& Cancel)
{
    if (!Url.starts_with("http://"))
    {
        return {false, false, "The model server URL must start with http://"};
    }

    nlohmann::json Body;
    Body["stream"] = true;
    Body["messages"] = nlohmann::json::array();
    for (const ChatMessage& Message : Messages)
    {
        Body["messages"].push_back({{"role", GetRoleName(Message.Role)}, {"content", Message.Content}});
    }

    httplib::Client Client(Url);
    Client.set_connection_timeout(std::chrono::seconds(5));
    // A phone can take minutes to read a long prompt before the first token.
    Client.set_read_timeout(std::chrono::seconds(600));

    StreamParser Parser;
    std::string ErrorBody;
    int Status = 0;

    httplib::Request Request;
    Request.method = "POST";
    Request.path = "/v1/chat/completions";
    Request.set_header("Content-Type", "application/json");
    Request.body = Body.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    Request.response_handler = [&](const httplib::Response& Response)
    {
        Status = Response.status;
        return !Cancel.load();
    };
    Request.content_receiver = [&](const char* Data, std::size_t Length, std::size_t, std::size_t)
    {
        if (Cancel.load())
        {
            return false;
        }
        if (Status != 200)
        {
            ErrorBody.append(Data, Length);
            return ErrorBody.size() <= MaximumErrorBytes;
        }
        return Parser.Feed(std::string_view(Data, Length), OnToken);
    };

    // The watcher ends the request even while no data is arriving.
    std::atomic<bool> Finished = false;
    std::thread Watcher([&]
    {
        while (!Finished.load())
        {
            if (Cancel.load())
            {
                Client.stop();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    });
    const auto Response = Client.send(Request);
    Finished = true;
    Watcher.join();

    if (Cancel.load())
    {
        return {false, true, {}};
    }
    if (!Parser.GetError().empty())
    {
        return {false, false, Parser.GetError()};
    }
    if (Status != 0 && Status != 200)
    {
        return {false, false, ReadErrorMessage(ErrorBody, Status)};
    }
    if (Parser.IsDone())
    {
        return {true, false, {}};
    }
    if (!Response)
    {
        return {false, false, "Cannot talk to the model server at " + Url + " (" +
                                  httplib::to_string(Response.error()) + ")."};
    }
    return {false, false, "The reply ended before it was complete."};
}

}

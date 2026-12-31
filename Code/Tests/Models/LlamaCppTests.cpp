#include <PCH/PCH.h>

#include <Models/Models.h>

#include "Tests/Support/Check.h"

#include <cpp-httplib/httplib.h>

int main()
{
    using Wryden::Testing::Check;

    // The parser must cope with events split at any byte.
    const std::string Stream =
        "data: {\"choices\":[{\"delta\":{\"role\":\"assistant\",\"content\":null}}]}\r\n\r\n"
        "data: {\"choices\":[{\"delta\":{\"content\":\"Hel\"}}]}\n\n"
        "data: {\"choices\":[{\"delta\":{\"content\":\"lo\"}}]}\n\n"
        "data: [DONE]\n\n";
    Wryden::StreamParser Parser;
    std::string Reply;
    const auto Collect = [&](std::string_view Token) { Reply.append(Token); };
    for (const char Byte : Stream)
    {
        Check(Parser.Feed(std::string_view(&Byte, 1), Collect), "valid stream");
    }
    Check(Reply == "Hello" && Parser.IsDone(), "split events are joined");

    Wryden::StreamParser Broken;
    Check(!Broken.Feed("data: nonsense\n", Collect), "invalid data is rejected");

    // A fake llama-server, so no model is needed.
    httplib::Server Server;
    Server.Get("/props", [](const httplib::Request&, httplib::Response& Response)
    {
        Response.set_content(R"({"model_path":"/m/test.gguf","default_generation_settings":{"n_ctx":4096}})",
                             "application/json");
    });
    std::atomic<int> Mode = 0;
    Server.Post("/v1/chat/completions", [&](const httplib::Request&, httplib::Response& Response)
    {
        if (Mode == 0)
        {
            Response.set_content(Stream, "text/event-stream");
        }
        else if (Mode == 1)
        {
            Response.status = 400;
            Response.set_content(R"({"error":{"message":"too long"}})", "application/json");
        }
        else
        {
            // Stay silent, as a phone does while it reads a long prompt.
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    });
    const int Port = Server.bind_to_any_port("127.0.0.1");
    std::thread ServerThread([&] { Server.listen_after_bind(); });
    Server.wait_until_ready();

    Wryden::LlamaCppClient Client("http://127.0.0.1:" + std::to_string(Port) + "/");
    const auto Info = Client.GetInfo();
    Check(Info && Info->Name == "test.gguf" && Info->ContextLength == 4096, "server info");

    const std::vector<Wryden::ChatMessage> Messages = {{Wryden::MessageRole::User, "Hi \xff"}};
    std::atomic<bool> Cancel = false;
    Reply.clear();
    Check(Client.Generate(Messages, Collect, Cancel).Succeeded && Reply == "Hello", "streamed reply");

    Mode = 1;
    Check(Client.Generate(Messages, Collect, Cancel).Error == "too long", "server error is shown");

    Mode = 2;
    std::thread Canceller([&]
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        Cancel = true;
    });
    const auto Start = std::chrono::steady_clock::now();
    Check(Client.Generate(Messages, Collect, Cancel).Cancelled, "cancel is reported");
    Check(std::chrono::steady_clock::now() - Start < std::chrono::milliseconds(1500), "cancel is prompt");
    Canceller.join();

    Server.stop();
    ServerThread.join();

    Cancel = false;
    Check(!Client.GetInfo(), "stopped server has no info");
    Check(!Client.Generate(Messages, Collect, Cancel).Succeeded, "stopped server fails");
    return Wryden::Testing::Finish();
}

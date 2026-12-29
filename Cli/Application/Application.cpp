#include <PCH/PCH.h>

#include <Agent/Agent.h>
#include <Chats/Chats.h>
#include <Core/Core.h>
#include <Models/Models.h>

#include "Cli/Application/Application.h"
#include "Cli/Commands/CommandDispatcher.h"
#include "Cli/Input/Interrupt.h"
#include "Cli/Rendering/Renderer.h"

namespace Rui
{

namespace
{

constexpr std::string_view DefaultUrl = "http://127.0.0.1:8080";

int RunInteractive(const std::string& Url)
{
    const Renderer Output(std::cout);
    Output.ShowBanner(GetVersion());

    const auto Data = GetDataDirectory();
    if (!Data.Succeeded)
    {
        std::cerr << Data.Error << '\n';
        return 1;
    }
    ChatSessionManager Chats(Data.Path);

    LlamaCppClient Model(Url);
    AgentLoop Agent(Model, Chats, [&](std::string_view Error) { Output.ShowLine(Error); });
    if (const auto Info = Model.GetInfo())
    {
        Output.ShowLine("Model: " + (Info->Name.empty() ? Url : Info->Name));
    }
    else
    {
        Output.ShowLine("No model server at " + Url + ". Start llama-server, then chat.");
    }

    std::string Line;
    while (true)
    {
        Output.ShowPrompt();
        if (!std::getline(std::cin, Line))
        {
            Output.ShowLine("");
            return 0;
        }

        const CommandResult Result = DispatchCommand(Line);
        if (!Result.Output.empty())
        {
            Output.ShowLine(Result.Output);
        }
        if (Result.ClearHistory)
        {
            Agent.StartNewChat();
        }
        if (!Result.Message.empty())
        {
            const InterruptScope Interrupt;
            const GenerationResult Reply = Agent.Respond(
                Result.Message,
                [&](std::string_view Token) { Output.ShowToken(Token); },
                Interrupt.GetFlag());
            Output.ShowLine("");
            if (Reply.Cancelled)
            {
                Output.ShowLine("Stopped.");
            }
            else if (!Reply.Succeeded)
            {
                Output.ShowLine("Error: " + Reply.Error);
            }
        }
        if (Result.ShouldExit)
        {
            return 0;
        }
    }
}

}

int RunApplication(int ArgumentCount, const char* const* Arguments)
{
    if (ArgumentCount <= 1)
    {
        return RunInteractive(std::string(DefaultUrl));
    }

    const std::string_view Option = Arguments[1];
    if (ArgumentCount == 3 && Option == "--url")
    {
        return RunInteractive(Arguments[2]);
    }
    if (ArgumentCount == 2 && Option == "--version")
    {
        std::cout << "Rui " << GetVersion() << '\n';
        return 0;
    }
    if (ArgumentCount == 2 && Option == "--help")
    {
        std::cout << "Usage: Rui [--url http://host:port | --help | --version]\n";
        return 0;
    }

    std::cerr << "Unknown arguments. Run 'Rui --help'.\n";
    return 2;
}

}

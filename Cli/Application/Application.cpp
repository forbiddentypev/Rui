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

std::string_view RoleLabel(MessageRole Role)
{
    switch (Role)
    {
    case MessageRole::System:
        return "System: ";
    case MessageRole::User:
        return "You: ";
    case MessageRole::Assistant:
        return "Rui: ";
    }
    return "You: ";
}

void ShowHistory(const Renderer& Output, const std::vector<ChatMessage>& History)
{
    for (const ChatMessage& Message : History)
    {
        Output.ShowLine(std::string(RoleLabel(Message.Role)) + SanitizeChatText(Message.Content));
    }
}

std::string Trim(std::string_view Text)
{
    const auto First = Text.find_first_not_of(" \t\r\n");
    if (First == std::string_view::npos)
    {
        return {};
    }
    const auto Last = Text.find_last_not_of(" \t\r\n");
    return std::string(Text.substr(First, Last - First + 1));
}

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
    std::vector<std::string> ListedIds;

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

    const auto ShowChats = [&]()
    {
        std::string Error;
        const auto Summaries = Chats.List(Error);
        if (!Error.empty())
        {
            Output.ShowLine("Could not list chats: " + Error);
            return;
        }
        if (Summaries.empty())
        {
            Output.ShowLine("No saved chats yet.");
            ListedIds.clear();
            return;
        }
        ListedIds.clear();
        for (std::size_t Index = 0; Index < Summaries.size(); ++Index)
        {
            const ChatSummary& Summary = Summaries[Index];
            ListedIds.push_back(Summary.Id);
            Output.ShowLine(std::to_string(Index + 1) + "  " + Summary.Date + "  " +
                            SanitizeChatText(Summary.FirstMessage));
        }
    };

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
        if (Result.ListChats)
        {
            ShowChats();
        }
        if (Result.OpenChat)
        {
            const std::size_t Index = *Result.OpenChat;
            if (Index > ListedIds.size())
            {
                Output.ShowLine("No chat with that number. Run /chats first.");
            }
            else if (!Chats.GetStorage().Exists(ListedIds[Index - 1]))
            {
                Output.ShowLine("That chat no longer exists. Run /chats first.");
            }
            else
            {
                std::string Error;
                if (!Agent.OpenChat(ListedIds[Index - 1], Error))
                {
                    Output.ShowLine("Could not open chat: " + Error);
                }
                else
                {
                    ShowHistory(Output, Agent.GetHistory());
                }
            }
        }
        if (Result.DeleteChat)
        {
            const std::size_t Index = *Result.DeleteChat;
            if (Index > ListedIds.size())
            {
                Output.ShowLine("No chat with that number. Run /chats first.");
            }
            else
            {
                Output.ShowLine("Delete chat " + std::to_string(Index) + "? [y/N]");
                Output.ShowPrompt();
                std::string Confirmation;
                const bool Answered = static_cast<bool>(std::getline(std::cin, Confirmation));
                if (Answered && Trim(Confirmation) == "y")
                {
                    std::string Error;
                    if (!Chats.Delete(ListedIds[Index - 1], Error))
                    {
                        Output.ShowLine("Could not delete chat: " + Error);
                    }
                    else
                    {
                        Output.ShowLine("Chat deleted.");
                        ListedIds.clear();
                    }
                }
                else
                {
                    Output.ShowLine("Not deleted.");
                }
                if (!Answered)
                {
                    return 0;
                }
            }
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

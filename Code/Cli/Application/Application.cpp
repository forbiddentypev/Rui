#include <PCH/PCH.h>

#include <Agent/Agent.h>
#include <Chats/Chats.h>
#include <Core/Core.h>
#include <Models/Models.h>

#include "Cli/Application/Application.h"
#include "Cli/Commands/CommandDispatcher.h"
#include "Cli/Input/Interrupt.h"
#include "Cli/Input/LineEditor.h"
#include "Cli/Rendering/Motion.h"
#include "Cli/Rendering/Renderer.h"
#include "Cli/Rendering/Screens.h"

#include <unistd.h>

namespace Wryden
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
        return "Wryden: ";
    }
    return "You: ";
}

void ShowHistory(const Renderer& Output, const std::vector<ChatMessage>& History)
{
    for (const ChatMessage& Message : History)
    {
        const std::string Text = SanitizeChatText(Message.Content);
        if (Message.Role == MessageRole::User)
        {
            Output.ShowUserMessage(Text);
        }
        else if (Message.Role == MessageRole::Assistant)
        {
            Output.ShowAssistantMessage(Text);
        }
        else
        {
            Output.ShowLine(std::string(RoleLabel(Message.Role)) + Text);
        }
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

std::string UserName()
{
    for (const char* Variable : {"WRYDEN_USER", "USER"})
    {
        const char* Value = std::getenv(Variable);
        if (Value != nullptr && *Value != '\0')
        {
            return Value;
        }
    }
    return "friend";
}

// Sets the window title and dark background, and undoes the background on exit.
class TerminalTheme
{
public:
    TerminalTheme(bool Interactive, bool Colored)
        : Active(Interactive && Colored)
    {
        if (Active)
        {
            std::cout << "\x1b]0;Wryden · Artnae AI Agent\x07\x1b]11;#07070f\x07"
                         "\x1b]10;#d8d8f2\x07\x1b[H\x1b[2J";
        }
    }

    ~TerminalTheme()
    {
        if (Active)
        {
            std::cout << "\x1b]110\x07\x1b]111\x07" << std::flush;
        }
    }

    TerminalTheme(const TerminalTheme&) = delete;
    TerminalTheme& operator=(const TerminalTheme&) = delete;

private:
    bool Active;
};

int RunInteractive(const std::string& Url)
{
    const auto Started = std::chrono::steady_clock::now();
    const char* Terminal = std::getenv("TERM");
    const bool Interactive = isatty(STDIN_FILENO) != 0 && isatty(STDOUT_FILENO) != 0 &&
                             (Terminal == nullptr || std::string_view(Terminal) != "dumb");
    const bool Colored = Interactive && std::getenv("NO_COLOR") == nullptr;
    const Renderer Output(std::cout, Colored, Interactive);
    if (!Interactive)
    {
        Output.ShowBanner(GetVersion());
    }

    const auto Data = GetDataDirectory();
    if (!Data.Succeeded)
    {
        std::cerr << Data.Error << '\n';
        return 1;
    }
    WrydenApplication Wryden(
        DataDirectory(Data.ConfigPath.empty() ? Data.Path / "config/wryden" : Data.ConfigPath,
                      Data.DataPath.empty() ? Data.Path / "data/wryden" : Data.DataPath,
                      Data.CachePath.empty() ? Data.Path / "cache/wryden" : Data.CachePath),
        Url);
    std::string InitializationError;
    if (!Wryden.Initialize(InitializationError))
    {
        std::cerr << InitializationError << '\n';
        return 1;
    }
    std::vector<std::string> ListedIds;

    std::string ModelName;
    bool Online = false;
    const auto CheckModel = [&]()
    {
        const auto Info = Wryden.GetModelInfo();
        Online = Info.has_value();
        ModelName = !Info ? "" : Info->Name.empty() ? Url : std::filesystem::path(Info->Name).filename().string();
    };
    CheckModel();

    SystemProbe Probe;
    const char* Home = std::getenv("HOME");
    const std::filesystem::path DiskPath = Home != nullptr ? Home : "/";
    const auto ShowHome = [&]()
    {
        HomeInfo Info;
        Info.Version = std::string(GetVersion());
        Info.ModelName = ModelName;
        Info.Platform = GetPlatformName();
        Info.Uptime = FormatUptime(
            std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - Started));
        Info.UserName = UserName();
        Info.Status = Probe.Read(DiskPath);
        for (const std::string& Line : BuildHomeScreen(Info, TerminalColumns(), Colored))
        {
            Output.ShowLine(Line);
        }
    };
    const auto RedrawHome = [&]()
    {
        std::cout << "\x1b[H\x1b[2J\x1b[3J";
        ShowHome();
    };

    const TerminalTheme Theme(Interactive, Colored);
    LineEditor Editor;
    MotionController IdleMotion(DetectReducedMotion());
    if (Interactive)
    {
        // A short pause gives the first CPU reading something to measure.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        ShowHome();
    }
    else if (Online)
    {
        Output.ShowLine("Model: " + ModelName);
    }
    else
    {
        Output.ShowLine("No model server at " + Url + ". Start llama-server, then chat.");
    }

    const auto ShowChats = [&]()
    {
        std::string Error;
        const auto Summaries = Wryden.ListChats(Error);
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
        if (Interactive)
        {
            PromptInfo State;
            State.Online = Online;
            State.Message = Online ? "Ready for your command..." : "Start llama-server.";
            State.MotionFrame = std::string(IdleMotion.GeometricFrame());
            const auto Entered = Editor.ReadLine(
                State,
                CommandNames(),
                RedrawHome,
                Colored,
                RedrawHome);
            if (!Entered)
            {
                return 0;
            }
            Line = *Entered;
            if (!Line.empty())
            {
                Output.ShowUserMessage(SanitizeChatText(Line));
            }
        }
        else
        {
            Output.ShowPrompt();
            if (!std::getline(std::cin, Line))
            {
                Output.ShowLine("");
                return 0;
            }
        }

        const CommandResult Result = DispatchCommand(Line);
        if (!Result.Output.empty())
        {
            Output.ShowLine(Result.Output);
        }
        if (Result.ClearHistory)
        {
            Wryden.StartNewChat();
        }
        if (Result.ShowStatus)
        {
            MotionAnimator Activity(Output, Interactive, Colored, Online);
            Activity.Start();
            Activity.Update(MotionPhase::Tool);
            CheckModel();
            Activity.Finish();
            ShowHome();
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
            else
            {
                std::string Error;
                if (!Wryden.OpenChat(ListedIds[Index - 1], Error))
                {
                    Output.ShowLine("Could not open chat: " + Error);
                }
                else
                {
                    ShowHistory(Output, Wryden.GetHistory());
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
                    if (!Wryden.DeleteChat(ListedIds[Index - 1], Error))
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
                    if (!Interactive)
                    {
                        return 0;
                    }
                    // Ctrl+D cancels the question without leaving Wryden.
                    std::cin.clear();
                    clearerr(stdin);
                }
            }
        }
        if (!Result.Message.empty())
        {
            const InterruptScope Interrupt;
            MotionAnimator Activity(Output, Interactive, Colored, Online);
            Activity.Start();
            auto Operation = Wryden.Submit(
                Result.Message,
                [&](std::string_view Token) { Output.ShowToken(Token); },
                Interrupt.GetFlag(),
                [&](AgentProgress Progress)
                {
                    switch (Progress)
                    {
                    case AgentProgress::Preparing:
                        Activity.Update(MotionPhase::Preparing);
                        break;
                    case AgentProgress::WaitingForModel:
                        Activity.Update(MotionPhase::WaitingForModel);
                        break;
                    case AgentProgress::Responding:
                        Activity.Update(MotionPhase::Responding);
                        Activity.BeginStreaming();
                        break;
                    case AgentProgress::Completed:
                    case AgentProgress::Failed:
                    case AgentProgress::Cancelled:
                        break;
                    }
                });
            const GenerationResult Reply = Operation.Wait();
            Activity.Finish();
            Output.FinishResponse();
            if (Reply.Succeeded != Online && !Reply.Cancelled)
            {
                CheckModel();
            }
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
        std::cout << "Wryden " << GetVersion() << '\n';
        return 0;
    }
    if (ArgumentCount == 2 && Option == "--help")
    {
        std::cout << "Usage: Wryden [--url http://host:port | --help | --version]\n";
        return 0;
    }

    std::cerr << "Unknown arguments. Run 'Wryden --help'.\n";
    return 2;
}

}

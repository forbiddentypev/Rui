#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Cli/Commands/CommandDispatcher.h"

namespace Rui
{

namespace
{

std::optional<std::size_t> ParseNumber(std::string_view Text)
{
    if (Text.empty())
    {
        return std::nullopt;
    }
    std::size_t Number = 0;
    for (const char Character : Text)
    {
        if (Character < '0' || Character > '9')
        {
            return std::nullopt;
        }
        const std::size_t Digit = static_cast<std::size_t>(Character - '0');
        if (Number > (std::numeric_limits<std::size_t>::max() - Digit) / 10)
        {
            return std::nullopt;
        }
        Number = Number * 10 + Digit;
    }
    if (Number == 0)
    {
        return std::nullopt;
    }
    return Number;
}

CommandResult OutputResult(std::string Message)
{
    CommandResult Result;
    Result.Output = std::move(Message);
    return Result;
}

CommandResult TextResult(std::string Text)
{
    CommandResult Result;
    Result.Message = std::move(Text);
    return Result;
}

}

const std::vector<std::string>& CommandNames()
{
    static const std::vector<std::string> Names{
        "/help", "/status", "/mem",     "/plan",  "/code",  "/game",   "/ai",
        "/exit", "/quit",   "/sm",      "/cf",    "/cr",    "/gi",     "/Mix",
        "/new",  "/clear",  "/chats",   "/open",  "/delete", "/version"};
    return Names;
}

CommandResult DispatchCommand(std::string_view Line)
{
    const auto First = Line.find_first_not_of(" \t\r");
    if (First == std::string_view::npos)
    {
        return {};
    }
    const auto Last = Line.find_last_not_of(" \t\r");
    const std::string_view Text = Line.substr(First, Last - First + 1);

    if (Text == "/exit" || Text == "/quit")
    {
        CommandResult Result;
        Result.Output = "Goodbye.";
        Result.ShouldExit = true;
        return Result;
    }
    if (Text == "/help")
    {
        return OutputResult("/help            Show this help\n"
                           "/version         Show the version\n"
                           "/status          System and agent status\n"
                           "/ai              Talk with Rui\n"
                           "/new             Start a new chat (also /clear)\n"
                           "/chats           List saved chats\n"
                           "/open <number>   Open a chat from the last list\n"
                           "/delete <number> Delete a saved chat\n"
                           "/clear           Start a new chat\n"
                           "/exit            Leave Rui (also /quit)\n"
                           "Not built yet: /mem /plan /code /game /sm /cf /cr /gi /Mix\n"
                           "Tab completes, Up/Down recall, Ctrl+D clears the screen.\n"
                           "Ctrl+C clears the input or stops a reply.");
    }
    if (Text == "/clear" || Text == "/new")
    {
        CommandResult Result;
        Result.Output = Text == "/new" ? "New chat started." : "Conversation cleared.";
        Result.ClearHistory = true;
        return Result;
    }
    if (Text == "/chats")
    {
        CommandResult Result;
        Result.ListChats = true;
        return Result;
    }
    if (Text.starts_with("/open") && (Text.size() == 5 || Text[5] == ' ' || Text[5] == '\t'))
    {
        auto Arguments = Text.substr(5);
        const auto Start = Arguments.find_first_not_of(" \t");
        if (Start != std::string_view::npos)
        {
            Arguments = Arguments.substr(Start);
        }
        const auto Number = ParseNumber(Arguments);
        if (!Number)
        {
            return OutputResult("Usage: /open <number>. Run /chats to see saved chats.");
        }
        CommandResult Result;
        Result.OpenChat = Number;
        return Result;
    }
    if (Text.starts_with("/delete") && (Text.size() == 7 || Text[7] == ' ' || Text[7] == '\t'))
    {
        auto Arguments = Text.substr(7);
        const auto Start = Arguments.find_first_not_of(" \t");
        if (Start != std::string_view::npos)
        {
            Arguments = Arguments.substr(Start);
        }
        const auto Number = ParseNumber(Arguments);
        if (!Number)
        {
            return OutputResult("Usage: /delete <number>. Run /chats to see saved chats.");
        }
        CommandResult Result;
        Result.DeleteChat = Number;
        return Result;
    }
    if (Text == "/status")
    {
        CommandResult Result;
        Result.ShowStatus = true;
        return Result;
    }
    if (Text == "/ai")
    {
        return OutputResult("Just type your message to talk with Rui.");
    }
    constexpr std::array<std::pair<std::string_view, std::string_view>, 10> Planned{
        {{"/mem", "Memory"},
         {"/plan", "Task planning"},
         {"/code", "Coding mode"},
         {"/game", "The Mofai Engine project"},
         {"/sm", "Smart mode"},
         {"/cf", "Code focus"},
         {"/cr", "Creative mode"},
         {"/gi", "General intelligence mode"},
         {"/Mix", "Mixed mode"},
         {"/mix", "Mixed mode"}}};
    for (const auto& [Name, Feature] : Planned)
    {
        if (Text == Name)
        {
            return OutputResult(std::string(Feature) + " is not available yet.");
        }
    }
    if (Text == "/version")
    {
        return OutputResult("Rui " + std::string(GetVersion()));
    }
    if (Text.front() == '/')
    {
        return OutputResult("Unknown command: " + std::string(Text) + ". Type /help.");
    }
    return TextResult(std::string(Text));
}

}

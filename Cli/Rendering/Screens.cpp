#include <PCH/PCH.h>

#include "Cli/Rendering/Canvas.h"
#include "Cli/Rendering/Screens.h"

namespace Rui
{

namespace
{

constexpr int MaximumColumns = 132;
constexpr int WideColumns = 128;
constexpr int MediumColumns = 80;

struct Entry
{
    std::string_view Name;
    std::string_view Description;
};

constexpr std::array<Entry, 4> FirstCommands{{{"/help", "Show all commands"},
                                              {"/status", "System & agent status"},
                                              {"/mem", "View memory & context"},
                                              {"/plan", "Plan a task"}}};

constexpr std::array<Entry, 4> SecondCommands{{{"/code", "Open coding mode"},
                                               {"/game", "Project: Mofai Engine"},
                                               {"/ai", "Talk with Rui"},
                                               {"/exit", "Quit"}}};

constexpr std::array<Entry, 5> Shortcuts{{{"/sm", "Smart mode"},
                                          {"/cf", "Code focus"},
                                          {"/cr", "Creative mode"},
                                          {"/gi", "General intelligence"},
                                          {"/Mix", "Mixed mode"}}};

template <std::size_t Count>
void DrawEntries(Canvas& Screen, int Column, int Row, int NameWidth, const std::array<Entry, Count>& Entries)
{
    for (const Entry& Item : Entries)
    {
        Screen.Write(Column, Row, Item.Name);
        const int Next = Screen.Write(Column + NameWidth, Row, "- ");
        Screen.Write(Next, Row, Item.Description);
        ++Row;
    }
}

void DrawLogo(Canvas& Screen, int Column, int Row)
{
    constexpr std::array<std::string_view, 6> Mark{"    ▟████████▙",
                                                   "    ▔▔▔▔▔▔▔███",
                                                   "    ▟▛▗████▟██▛",
                                                   "  ▗▟▛▗▟▛▜██▛▀",
                                                   " ▗▛▘▟▛   ▜██▙",
                                                   "▗▘ ▟▘     ▜██▙"};
    constexpr std::array<std::string_view, 4> Name{"█▀▀▀▄         ▄",
                                                   "█▄▄▄▀  █   █  ▄",
                                                   "█ ▀▄   █   █  █",
                                                   "▀   ▀  ▀▀▀▀▀  ▀"};
    for (std::size_t Index = 0; Index < Mark.size(); ++Index)
    {
        Screen.Write(Column, Row + static_cast<int>(Index), Mark[Index], Color::Accent);
    }
    Screen.Write(Column + 16, Row, "✦", Color::Accent);
    for (std::size_t Index = 0; Index < Name.size(); ++Index)
    {
        Screen.Write(Column + 19, Row + 2 + static_cast<int>(Index), Name[Index]);
    }
    Screen.Write(Column + 8, Row + 7, "Your AI Agent. Always here.", Color::Accent);
}

void DrawDetails(Canvas& Screen, int Column, int Row, const HomeInfo& Info, int ValueWidth)
{
    const std::array<std::pair<std::string_view, std::string>, 5> Details{
        {{"Artnae", "v" + Info.Version},
         {"Rui Core", Info.ModelName.empty() ? "Not connected" : Info.ModelName},
         {"Runtime", "C++ / Native"},
         {"Platform", Info.Platform},
         {"Uptime", Info.Uptime}}};
    for (const auto& [Label, Value] : Details)
    {
        Screen.Write(Column, Row, Label);
        Screen.Write(Column + 11, Row, ":");
        Screen.Write(Column + 13, Row, Value.substr(0, static_cast<std::size_t>(std::max(ValueWidth, 0))));
        ++Row;
    }
}

void DrawQuote(Canvas& Screen, int Column, int Row)
{
    Screen.Write(Column, Row, "\"Build. Learn. Create.\"", Color::Accent);
    Screen.Write(Column + 1, Row + 1, "Together.", Color::Accent);
    Screen.Write(Column + 17, Row + 3, "— Rui", Color::Accent);
}

// Occupies seven rows.
void DrawStatus(Canvas& Screen, int Column, int Row, int Width, const SystemStatus& Status)
{
    Screen.Box(Column, Row, Width, 7, Color::Accent);
    Screen.Write(Column + 2, Row + 1, "●", Color::Green);
    Screen.Write(Column + 5, Row + 1, "System Status");
    const std::array<std::array<std::string_view, 3>, 4> Rows{{{"▣", "CPU", Status.Cpu},
                                                               {"▤", "RAM", Status.Ram},
                                                               {"◫", "Disk", Status.Disk},
                                                               {"◷", "Load", Status.Load}}};
    int Line = Row + 2;
    for (const auto& [Icon, Label, Value] : Rows)
    {
        // Clip long values inside the border.
        Screen.Write(Column + 2, Line, Icon, Color::Accent);
        Screen.Write(Column + 5, Line, Label);
        Screen.Write(Column + 12, Line, ":");
        Screen.Write(Column + 14, Line, Value.substr(0, static_cast<std::size_t>(std::max(Width - 15, 0))));
        ++Line;
    }
}

int DrawWelcome(Canvas& Screen, int Row, const std::string& UserName, int Columns)
{
    Screen.Write(1, Row, ">", Color::Accent);
    int Column = Screen.Write(4, Row, "Welcome back, ");
    if (Column + DisplayWidth(UserName) + 1 > Columns)
    {
        Column = 4;
        ++Row;
    }
    Column = Screen.Write(Column, Row, UserName, Color::Accent);
    Screen.Write(Column, Row, "!", Color::Accent);
    ++Row;
    if (Columns >= 52)
    {
        Screen.Write(4, Row, "Rui is ready. What shall we build today?");
        ++Row;
    }
    else
    {
        Screen.Write(4, Row, "Rui is ready.");
        Screen.Write(4, Row + 1, "What shall we build today?");
        Row += 2;
    }
    Screen.Horizontal(1, Row + 1, Columns - 2, Color::Accent);
    return Row + 2;
}

}

std::vector<std::string> BuildHomeScreen(const HomeInfo& Info, int Columns, bool Colored)
{
    Columns = std::min(Columns, MaximumColumns);
    Canvas Screen(Columns, 64);
    int Row = 0;
    const auto Title = [&](int Column, std::string_view Icon, std::string_view Text, Color IconColor)
    {
        const int Next = Screen.Write(Column, Row, Icon, IconColor);
        Screen.Write(Next + 1, Row, Text, Color::Accent);
    };

    if (Columns >= WideColumns)
    {
        DrawLogo(Screen, 2, 1);
        Screen.Vertical(39, 1, 8);
        DrawDetails(Screen, 41, 2, Info, 20);
        Screen.Vertical(74, 1, 8, Color::Accent);
        DrawQuote(Screen, 75, 3);
        DrawStatus(Screen, 99, 1, Columns - 99, Info.Status);
        Row = DrawWelcome(Screen, 10, Info.UserName, Columns) + 1;

        Screen.Box(1, Row, Columns - 2, 9);
        ++Row;
        Title(3, "⚡", "Quick Commands:", Color::Accent);
        Title(89, "⭐", "Rui Shortcuts:", Color::Gold);
        DrawEntries(Screen, 3, Row + 2, 11, FirstCommands);
        Screen.Vertical(43, Row + 2, 4);
        DrawEntries(Screen, 46, Row + 2, 8, SecondCommands);
        Screen.Vertical(86, Row, 7);
        DrawEntries(Screen, 89, Row + 2, 9, Shortcuts);
        Row += 8;
    }
    else
    {
        if (Columns >= MediumColumns)
        {
            DrawLogo(Screen, 1, 1);
            DrawDetails(Screen, 42, 2, Info, Columns - 55);
            DrawQuote(Screen, 3, 10);
            DrawStatus(Screen, 42, 9, std::min(Columns - 43, 36), Info.Status);
            Row = 17;
        }
        else
        {
            DrawLogo(Screen, 1, 1);
            DrawDetails(Screen, 1, 10, Info, Columns - 14);
            DrawStatus(Screen, 0, 16, std::min(Columns, 36), Info.Status);
            Row = 24;
        }
        Row = DrawWelcome(Screen, Row, Info.UserName, Columns) + 1;

        const bool SideBySide = Columns >= MediumColumns;
        const int Height = SideBySide ? 14 : 18;
        Screen.Box(0, Row, Columns, Height);
        ++Row;
        Title(2, "⚡", "Quick Commands:", Color::Accent);
        DrawEntries(Screen, 2, Row + 1, 9, FirstCommands);
        if (SideBySide)
        {
            DrawEntries(Screen, 42, Row + 1, 8, SecondCommands);
            Row += 5;
        }
        else
        {
            DrawEntries(Screen, 2, Row + 5, 9, SecondCommands);
            Row += 9;
        }
        ++Row;
        Title(2, "⭐", "Rui Shortcuts:", Color::Gold);
        DrawEntries(Screen, 2, Row + 1, 9, Shortcuts);
        Row += 7;
    }

    auto Lines = Screen.Lines(Colored);
    Lines.resize(static_cast<std::size_t>(Row));
    return Lines;
}

PromptView BuildPrompt(const PromptInfo& Info, int Columns, bool Colored)
{
    Columns = std::max(std::min(Columns, MaximumColumns), 20);
    Canvas Screen(Columns, 6);

    Screen.Write(2, 0, "●", Info.Online ? Color::Green : Color::Red);
    int Column = Screen.Write(5, 0, "Rui » ");
    Column = Screen.Write(Column, 0, Info.Online ? "Online" : "Offline");
    Column = Screen.Write(Column, 0, "  |  ", Color::Dim);
    Screen.Write(Column, 0, Info.Message);

    Screen.Box(1, 1, Columns - 2, 3, Color::Accent);
    Screen.Write(3, 2, ">", Color::Accent);
    Screen.Write(Columns - 7, 2, "▞▞▞▞", Color::Accent);

    // Scroll long input so the cursor stays inside the box.
    constexpr int InputStart = 5;
    const int Space = std::max(Columns - InputStart - 8, 1);
    const std::size_t Cursor = std::min(Info.Cursor, Info.Input.size());
    std::size_t Start = 0;
    while (Start < Cursor &&
           DisplayWidth(std::string_view(Info.Input).substr(Start, Cursor - Start)) >= Space)
    {
        ++Start;
        while (Start < Cursor && (static_cast<unsigned char>(Info.Input[Start]) & 0xC0) == 0x80)
        {
            ++Start;
        }
    }
    std::size_t End = Start;
    while (End < Info.Input.size())
    {
        std::size_t Next = End + 1;
        while (Next < Info.Input.size() && (static_cast<unsigned char>(Info.Input[Next]) & 0xC0) == 0x80)
        {
            ++Next;
        }
        if (DisplayWidth(std::string_view(Info.Input).substr(Start, Next - Start)) > Space)
        {
            break;
        }
        End = Next;
    }
    Screen.Write(InputStart, 2, std::string_view(Info.Input).substr(Start, End - Start));

    Screen.Horizontal(1, 4, Columns - 2, Color::Dim);
    const std::string_view Hints =
        Columns >= 90 ? "Tab: autocomplete  |  ↑↓: history  |  Ctrl+C: cancel  |  Ctrl+D: clear"
        : Columns >= 60 ? "Tab | ↑↓ history | ^C cancel | ^D clear"
                        : "Tab | ↑↓ | ^C | ^D";
    Screen.Write(1, 5, Hints, Color::Dim);
    const int Brand = Columns - 17;
    if (Brand > DisplayWidth(Hints) + 2)
    {
        Screen.Write(Brand, 5, "Artnae  ∞  Rui", Color::Accent);
    }

    PromptView View;
    View.Lines = Screen.Lines(Colored);
    View.CursorRow = 2;
    View.CursorColumn =
        InputStart + DisplayWidth(std::string_view(Info.Input).substr(Start, Cursor - Start));
    return View;
}

}

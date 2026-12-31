#include <PCH/PCH.h>

#include "Cli/Rendering/Canvas.h"
#include "Cli/Rendering/Motion.h"
#include "Cli/Rendering/Screens.h"

namespace Wryden
{

namespace
{

constexpr int MaximumColumns = 160;
constexpr int WideColumns = 110;
constexpr int MediumColumns = 70;

struct Entry
{
    std::string_view Name;
    std::string_view Description;
};

constexpr std::array<Entry, 4> QuickCommands{{{"/help", "Show all commands"},
                                               {"/status", "System and agent status"},
                                               {"/mem", "View memory and context"},
                                               {"/plan", "Plan a task"}}};

constexpr std::array<Entry, 4> DeveloperTools{{{"/code", "Open coding mode"},
                                                {"/game", "Open the Mofai project workflow"},
                                                {"/ai", "Talk with Wryden"},
                                                {"/exit", "Exit Wryden"}}};

void DrawEntries(Canvas& Screen, int Column, int Row, int NameWidth,
                 const std::array<Entry, 4>& Entries)
{
    for (const Entry& Item : Entries)
    {
        Screen.Write(Column, Row, Item.Name, Color::Accent);
        Screen.Write(Column + NameWidth, Row, Item.Description);
        ++Row;
    }
}

void DrawWrydenMark(Canvas& Screen, int Column, int Row)
{
    if (DetectUnicodeTerminal())
    {
        Screen.Write(Column, Row,     "  /\\  ", Color::Accent);
        Screen.Write(Column, Row + 1, " /  \\ ", Color::Accent);
        Screen.Write(Column, Row + 2, "< /\\ >", Color::Accent);
        Screen.Write(Column, Row + 3, " \\  / ", Color::Accent);
        Screen.Write(Column, Row + 4, "  \\/  ", Color::Accent);
    }
    else
    {
        Screen.Write(Column, Row,     "/\\", Color::Accent);
        Screen.Write(Column, Row + 1, "##", Color::Accent);
        Screen.Write(Column, Row + 2, "<>", Color::Accent);
        Screen.Write(Column, Row + 3, "##", Color::Accent);
        Screen.Write(Column, Row + 4, "\\/", Color::Accent);
    }
}

void DrawStatus(Canvas& Screen, int Column, int Row, int Width, const SystemStatus& Status)
{
    const int PanelWidth = std::min(Width, 80);
    if (PanelWidth < 24)
    {
        return;
    }
    Screen.Box(Column, Row, PanelWidth, 7, Color::Accent);
    Screen.Write(Column + 2, Row + 1, "System Status", Color::Text);
    const std::array<std::pair<std::string_view, std::string>, 4> Rows{{
        {"CPU", Status.Cpu.empty() ? "Unavailable" : Status.Cpu},
        {"RAM", Status.Ram.empty() ? "Unavailable" : Status.Ram},
        {"Disk", Status.Disk.empty() ? "Unavailable" : Status.Disk},
        {"Load", Status.Load.empty() ? "Unavailable" : Status.Load}}};
    int Line = Row + 2;
    for (const auto& [Label, Value] : Rows)
    {
        Screen.Write(Column + 2, Line, Label);
        Screen.Write(Column + 8, Line, ":");
        Screen.Write(Column + 10, Line,
                     Value.substr(0, static_cast<std::size_t>(std::max(PanelWidth - 12, 0))));
        ++Line;
    }
}

std::size_t GlyphSize(std::string_view Text, std::size_t Offset)
{
    const auto Lead = static_cast<unsigned char>(Text[Offset]);
    const std::size_t Length = Lead >= 0xF0 ? 4 : Lead >= 0xE0 ? 3 : Lead >= 0xC0 ? 2 : 1;
    return std::min(Length, Text.size() - Offset);
}

bool IsWhitespace(char Character)
{
    return Character == ' ' || Character == '\t' || Character == '\r' || Character == '\n';
}

std::vector<std::string> WrapMessage(std::string_view Text, int MaximumWidth)
{
    std::vector<std::string> Lines;
    std::string Current;
    int CurrentWidth = 0;
    const auto FinishLine = [&]()
    {
        Lines.push_back(std::move(Current));
        Current.clear();
        CurrentWidth = 0;
    };

    std::size_t Offset = 0;
    while (Offset < Text.size())
    {
        if (Text[Offset] == '\n')
        {
            FinishLine();
            ++Offset;
            continue;
        }
        if (IsWhitespace(Text[Offset]))
        {
            ++Offset;
            continue;
        }

        const std::size_t Start = Offset;
        while (Offset < Text.size() && !IsWhitespace(Text[Offset]))
        {
            Offset += GlyphSize(Text, Offset);
        }
        const std::string_view Word = Text.substr(Start, Offset - Start);
        const int WordWidth = DisplayWidth(Word);
        const int SpaceWidth = Current.empty() ? 0 : 1;
        if (WordWidth <= MaximumWidth)
        {
            if (!Current.empty() && CurrentWidth + SpaceWidth + WordWidth > MaximumWidth)
            {
                FinishLine();
            }
            else if (SpaceWidth != 0)
            {
                Current += ' ';
                ++CurrentWidth;
            }
            Current.append(Word);
            CurrentWidth += WordWidth;
            continue;
        }

        if (!Current.empty())
        {
            FinishLine();
        }
        std::size_t GlyphOffset = 0;
        while (GlyphOffset < Word.size())
        {
            const std::size_t Length = GlyphSize(Word, GlyphOffset);
            const std::string_view Glyph = Word.substr(GlyphOffset, Length);
            const int Width = DisplayWidth(Glyph);
            if (Width > 0 && !Current.empty() && CurrentWidth + Width > MaximumWidth)
            {
                FinishLine();
            }
            Current.append(Glyph);
            CurrentWidth += Width;
            GlyphOffset += Length;
        }
    }

    if (!Current.empty() || Lines.empty())
    {
        Lines.push_back(std::move(Current));
    }
    return Lines;
}

void DrawOuterFrame(Canvas& Screen, int Columns, int Rows)
{
    Screen.Box(0, 0, Columns, Rows, Color::Accent);
}

int DrawWelcome(Canvas& Screen, int Row, const std::string& UserName, int Columns)
{
    Screen.Write(1, Row, "Welcome back, ", Color::Text);
    int Column = 15;
    if (Columns < 34)
    {
        Screen.Write(1, Row, "Welcome,", Color::Text);
        Column = 10;
    }
    Column = Screen.Write(Column, Row, UserName, Color::Accent);
    Screen.Write(Column, Row, "!", Color::Text);
    Screen.Write(1, Row + 2, "Let's build something amazing today.", Color::Text);
    return Row + 4;
}

}

std::vector<std::string> BuildHomeScreen(const HomeInfo& Info, int Columns, bool Colored)
{
    Columns = std::min(std::max(Columns, 20), MaximumColumns);
    Canvas Screen(Columns, 48);

    if (Columns >= WideColumns)
    {
        Screen.Horizontal(0, 0, Columns, Color::Accent);
        DrawWrydenMark(Screen, 2, 1);
        Screen.Write(10, 1, "Wryden", Color::Accent);
        Screen.Write(18, 1, DetectUnicodeTerminal() ? "\xC2\xB7  AI Agent" : "-  AI Agent");
        const int StatusWidth = Columns >= 140 ? 38 : 34;
        DrawStatus(Screen, Columns - StatusWidth - 1, 7, StatusWidth, Info.Status);

        const int WelcomeWidth = Columns - StatusWidth - 5;
        if (WelcomeWidth > 30)
        {
            Screen.Write(2, 7, "Welcome back,", Color::Text);
            int Column = Screen.Write(2, 9, Info.UserName, Color::Accent);
            Screen.Write(Column, 9, "!", Color::Text);
            Screen.Write(2, 11, "Let's build something amazing today.", Color::Text);
        }

        int Row = 15;
        Screen.Box(1, Row, Columns - 2, 10, Color::Accent);
        Screen.Write(3, Row + 1, "Quick Commands", Color::Accent);
        DrawEntries(Screen, 3, Row + 3, 11, QuickCommands);

        const int Half = Columns / 2;
        Screen.Vertical(Half - 1, Row + 2, 6, Color::Border);
        Screen.Write(Half + 1, Row + 1, "Developer Tools", Color::Accent);
        DrawEntries(Screen, Half + 1, Row + 3, 8, DeveloperTools);
        Screen.Horizontal(1, Row + 10, Columns - 2, Color::Border);

        const int Height = Row + 11;
        DrawOuterFrame(Screen, Columns, Height);
        auto Lines = Screen.Lines(Colored);
        Lines.resize(static_cast<std::size_t>(Height));
        return Lines;
    }

    if (Columns >= MediumColumns)
    {
        Screen.Horizontal(0, 0, Columns, Color::Accent);
        DrawWrydenMark(Screen, 1, 1);
        Screen.Write(9, 1, "Wryden", Color::Accent);
        Screen.Write(17, 1, DetectUnicodeTerminal() ? "\xC2\xB7  AI Agent" : "-  AI Agent");
        int Row = DrawWelcome(Screen, 7, Info.UserName, Columns);
        DrawStatus(Screen, 1, Row, Columns - 2, Info.Status);
        Row += 8;
        Screen.Box(1, Row, Columns - 2, 7, Color::Accent);
        Screen.Write(3, Row + 1, "Quick Commands", Color::Accent);
        DrawEntries(Screen, 3, Row + 2, 11, QuickCommands);
        Row += 8;
        Screen.Box(1, Row, Columns - 2, 7, Color::Accent);
        Screen.Write(3, Row + 1, "Developer Tools", Color::Accent);
        DrawEntries(Screen, 3, Row + 2, 8, DeveloperTools);
        Row += 8;
        DrawOuterFrame(Screen, Columns, Row);
        auto Lines = Screen.Lines(Colored);
        Lines.resize(static_cast<std::size_t>(Row));
        return Lines;
    }

    Screen.Horizontal(0, 0, Columns, Color::Accent);
    Screen.Write(1, 1, "Wryden", Color::Accent);
    Screen.Write(9, 1, DetectUnicodeTerminal() ? "\xC2\xB7  AI Agent" : "-  AI Agent");
    int Row = 3;
    Row = DrawWelcome(Screen, Row, Info.UserName, Columns);
    DrawStatus(Screen, 1, Row, Columns - 2, Info.Status);
    Row += 8;
    Screen.Box(1, Row, Columns - 2, 17, Color::Accent);
    Screen.Write(3, Row + 1, "Quick Commands", Color::Accent);
    DrawEntries(Screen, 3, Row + 3, 10, QuickCommands);
    Screen.Write(3, Row + 8, "Developer Tools", Color::Accent);
    DrawEntries(Screen, 3, Row + 10, 8, DeveloperTools);
    Row += 18;

    DrawOuterFrame(Screen, Columns, Row);
    auto Lines = Screen.Lines(Colored);
    Lines.resize(static_cast<std::size_t>(Row));
    return Lines;
}

std::vector<std::string> BuildUserBubble(std::string_view Text, int Columns, bool Colored)
{
    Columns = std::clamp(Columns, 20, MaximumColumns);
    const int MaximumBubbleWidth = std::max(16, std::min(Columns - 4, Columns * 3 / 4));
    int NaturalWidth = 0;
    std::size_t LineStart = 0;
    while (LineStart <= Text.size())
    {
        const std::size_t LineEnd = Text.find('\n', LineStart);
        const std::size_t Length = LineEnd == std::string_view::npos ? Text.size() - LineStart
                                                                     : LineEnd - LineStart;
        NaturalWidth = std::max(NaturalWidth, DisplayWidth(Text.substr(LineStart, Length)));
        if (LineEnd == std::string_view::npos)
        {
            break;
        }
        LineStart = LineEnd + 1;
    }

    const int BubbleWidth = std::clamp(NaturalWidth + 4, 16, MaximumBubbleWidth);
    const int BubbleOffset = Columns - 2 - BubbleWidth;
    const int ContentWidth = BubbleWidth - 4;
    const std::vector<std::string> Wrapped = WrapMessage(Text, ContentWidth);
    const int Height = static_cast<int>(Wrapped.size()) + 2;

    Canvas Screen(Columns, Height);
    Screen.Vertical(0, 0, Height, Color::Accent);
    Screen.Vertical(Columns - 1, 0, Height, Color::Accent);
    Screen.Box(BubbleOffset, 0, BubbleWidth, Height, Color::Accent);
    Screen.Write(BubbleOffset + 2, 0, " You ", Color::Accent);
    for (std::size_t Index = 0; Index < Wrapped.size(); ++Index)
    {
        Screen.Write(BubbleOffset + 2, static_cast<int>(Index) + 1,
                     Wrapped[Index], Color::Text);
    }
    return Screen.Lines(Colored);
}

PromptView BuildPrompt(const PromptInfo& Info, int Columns, bool Colored)
{
    Columns = std::max(std::min(Columns, MaximumColumns), 20);
    Canvas Screen(Columns, 7);

    if (Info.Activity.empty() || Columns >= 52)
    {
        const std::string Frame = Info.MotionFrame.empty()
                                      ? std::string(DetectUnicodeTerminal() ? "\xE2\x97\x87" : "#")
                                      : Info.MotionFrame;
        Screen.Write(2, 0, Frame, Color::Accent);
        int Column = Screen.Write(5, 0, "Wryden");
        Column = Screen.Write(Column, 0, "  |  ", Color::Dim);
        Screen.Write(Column, 0, Info.Online ? "Online" : "Offline");
        if (!Info.Message.empty())
        {
            Column = Screen.Write(Column + 2, 0, "  ", Color::Dim);
            Screen.Write(Column, 0, Info.Message);
        }
    }
    if (!Info.Activity.empty())
    {
        const int ActivityColumn = std::max(Columns - 2 - DisplayWidth(Info.Activity), 2);
        Screen.Write(ActivityColumn, 0, Info.Activity, Color::Accent);
    }

    Screen.Box(1, 1, Columns - 2, 3, Color::Accent);
    Screen.Write(3, 2, ">", Color::Accent);

    constexpr int InputStart = 5;
    const int Space = std::max(Columns - InputStart - 3, 1);
    const std::size_t Cursor = std::min(Info.Cursor, Info.Input.size());
    std::size_t Start = 0;
    while (Start < Cursor &&
           DisplayWidth(std::string_view(Info.Input).substr(Start, Cursor - Start)) >= Space)
    {
        ++Start;
        while (Start < Cursor &&
               (static_cast<unsigned char>(Info.Input[Start]) & 0xC0) == 0x80)
        {
            ++Start;
        }
    }
    std::size_t End = Start;
    while (End < Info.Input.size())
    {
        std::size_t Next = End + 1;
        while (Next < Info.Input.size() &&
               (static_cast<unsigned char>(Info.Input[Next]) & 0xC0) == 0x80)
        {
            ++Next;
        }
        if (DisplayWidth(std::string_view(Info.Input).substr(Start, Next - Start)) > Space)
        {
            break;
        }
        End = Next;
    }
    Screen.Write(InputStart, 2,
                 std::string_view(Info.Input).substr(Start, End - Start));

    Screen.Horizontal(1, 4, Columns - 2, Color::Dim);
    const bool Unicode = DetectUnicodeTerminal();
    const std::string_view HistoryHint = Unicode ? "\xE2\x86\x91\xE2\x86\x93" : "up/down";
    const std::string Hints = Columns >= 90
                                  ? "Tab: autocomplete | " + std::string(HistoryHint) +
                                        ": history | Ctrl+C: cancel | Ctrl+D: clear"
                              : Columns >= 60
                                  ? "Tab | " + std::string(HistoryHint) + " | Ctrl+C | Ctrl+D"
                                  : "Tab | up/down | ^C | ^D";
    Screen.Write(1, 5, Hints, Color::Dim);
    if (Columns >= 62)
    {
        const std::string_view Brand = Unicode ? "Wryden\xE2\x84\xA2 | Artnae" : "Wryden(TM) | Artnae";
        const int BrandColumn = Columns - 19;
        if (BrandColumn > DisplayWidth(Hints) + 2)
        {
            Screen.Write(BrandColumn, 5, Brand, Color::Accent);
        }
    }
    Screen.Vertical(0, 0, 7, Color::Accent);
    Screen.Vertical(Columns - 1, 0, 7, Color::Accent);
    Screen.Horizontal(1, 6, Columns - 2, Color::Accent);
    Screen.Write(0, 6, DetectUnicodeTerminal() ? "\xE2\x95\xB0" : "+", Color::Accent);
    Screen.Write(Columns - 1, 6, DetectUnicodeTerminal() ? "\xE2\x95\xAF" : "+", Color::Accent);

    PromptView View;
    View.Lines = Screen.Lines(Colored);
    View.CursorRow = 2;
    View.CursorColumn =
        InputStart + DisplayWidth(std::string_view(Info.Input).substr(Start, Cursor - Start));
    return View;
}

}

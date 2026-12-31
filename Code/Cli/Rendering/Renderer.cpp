#include <PCH/PCH.h>

#include "Cli/Input/LineEditor.h"
#include "Cli/Rendering/Canvas.h"
#include "Cli/Rendering/Motion.h"
#include "Cli/Rendering/Renderer.h"
#include "Cli/Rendering/Screens.h"

namespace Wryden
{

namespace
{

constexpr std::string_view AccentColor = "\x1b[38;2;37;143;145m";
constexpr std::string_view TextColor = "\x1b[38;2;216;216;242m";

int TokenGlyphWidth(std::string_view Token, std::size_t Index)
{
    const auto Lead = static_cast<unsigned char>(Token[Index]);
    if ((Lead & 0xC0) == 0x80)
    {
        return 0;
    }
    const std::size_t Length = Lead >= 0xF0 ? 4 : Lead >= 0xE0 ? 3 : Lead >= 0xC0 ? 2 : 1;
    const std::size_t Available = std::min(Length, Token.size() - Index);
    const int Width = DisplayWidth(Token.substr(Index, Available));
    return Width == 0 && Lead < 0x80 ? 1 : Width;
}

}

Renderer::Renderer(std::ostream& TargetStream, bool UseColor, bool IsInteractive)
    : Stream(TargetStream)
    , Colored(UseColor)
    , Interactive(IsInteractive)
{
}

void Renderer::ShowBanner(std::string_view Version) const
{
    const std::lock_guard Lock(StreamMutex);
    Stream << "Wryden " << Version << "\nType /help for commands.\n";
}

void Renderer::ShowPrompt() const
{
    const std::lock_guard Lock(StreamMutex);
    ClearActivityLocked();
    Stream << "wryden> " << std::flush;
}

void Renderer::ShowUserMessage(std::string_view Text) const
{
    const int Columns = std::clamp(TerminalColumns() - 1, 20, 160);
    const std::vector<std::string> Lines = BuildUserBubble(Text, Columns, Colored);
    const std::lock_guard Lock(StreamMutex);
    ClearActivityLocked();
    for (const std::string& Line : Lines)
    {
        Stream << Line << '\n';
    }
    Stream << std::flush;
}

void Renderer::ShowAssistantMessage(std::string_view Text) const
{
    ShowToken(Text);
    FinishResponse();
}

// Control characters are removed so model output cannot drive the terminal.
void Renderer::ShowToken(std::string_view Token) const
{
    const std::lock_guard Lock(StreamMutex);
    ClearActivityLocked();
    const int Columns = std::clamp(TerminalColumns() - 1, 20, 160);
    const int RightPaddingColumn = Columns - 2;
    for (std::size_t Index = 0; Index < Token.size(); ++Index)
    {
        char Character = Token[Index];
        const auto Byte = static_cast<unsigned char>(Character);
        if (Character == '\n')
        {
            if (Colored)
            {
                Stream << "\x1b[39m";
            }
            Stream << '\n';
            ResponseHasOutput = true;
            ResponseEndsWithNewline = true;
            ResponseStarted = false;
            ResponseColumn = 0;
            continue;
        }
        if (Byte != '\t' && (Byte < 0x20 || Byte == 0x7F))
        {
            continue;
        }

        const int GlyphWidth = Character == '\t' ? 1 : TokenGlyphWidth(Token, Index);
        if (GlyphWidth == 0 && (Byte & 0xC0) != 0x80)
        {
            continue;
        }
        if (!ResponseStarted)
        {
            WriteResponsePrefixLocked();
        }
        if (GlyphWidth > 0 && ResponseColumn + GlyphWidth > RightPaddingColumn && ResponseColumn > 5)
        {
            if (Colored)
            {
                Stream << "\x1b[39m";
            }
            Stream << '\n';
            ResponseStarted = false;
            ResponseColumn = 0;
            WriteResponsePrefixLocked();
        }
        if (Character == '\t')
        {
            Character = ' ';
        }
        Stream << Character;
        ResponseColumn += GlyphWidth;
        ResponseHasOutput = true;
        ResponseEndsWithNewline = false;
    }
    Stream << std::flush;
}

void Renderer::FinishResponse() const
{
    const std::lock_guard Lock(StreamMutex);
    if (ResponseHasOutput && !ResponseEndsWithNewline)
    {
        if (Colored)
        {
            Stream << "\x1b[39m";
        }
        Stream << '\n' << std::flush;
    }
    ResponseStarted = false;
    ResponseHasOutput = false;
    ResponseEndsWithNewline = false;
    ResponseColumn = 0;
}

void Renderer::ShowLine(std::string_view Text) const
{
    const std::lock_guard Lock(StreamMutex);
    ClearActivityLocked();
    Stream << Text << '\n';
}

void Renderer::ShowActivityFrame(const std::vector<std::string>& Lines) const
{
    if (Lines.empty())
    {
        return;
    }
    const std::lock_guard Lock(StreamMutex);
    if (!ActivityVisible)
    {
        for (std::size_t Index = 0; Index < Lines.size(); ++Index)
        {
            Stream << Lines[Index];
            if (Index + 1 < Lines.size())
            {
                Stream << "\r\n";
            }
        }
        ActivityRows = Lines.size();
        if (ActivityRows > 1)
        {
            Stream << "\x1b[" << ActivityRows - 1 << "A";
        }
        Stream << '\r';
        ActivityVisible = true;
    }
    else
    {
        Stream << '\r';
        const std::size_t Rows = std::max(ActivityRows, Lines.size());
        for (std::size_t Index = 0; Index < Rows; ++Index)
        {
            Stream << "\x1b[2K";
            if (Index < Lines.size())
            {
                Stream << Lines[Index];
            }
            if (Index + 1 < Rows)
            {
                Stream << "\r\n";
            }
        }
        ActivityRows = Rows;
        if (ActivityRows > 1)
        {
            Stream << "\x1b[" << ActivityRows - 1 << "A";
        }
        Stream << '\r';
    }
    Stream << std::flush;
}

void Renderer::ClearActivityLocked() const
{
    if (!ActivityVisible)
    {
        return;
    }
    Stream << '\r';
    for (std::size_t Index = 0; Index < ActivityRows; ++Index)
    {
        Stream << "\x1b[2K";
        if (Index + 1 < ActivityRows)
        {
            Stream << "\r\n";
        }
    }
    if (ActivityRows > 1)
    {
        Stream << "\x1b[" << ActivityRows - 1 << "A";
    }
    Stream << '\r' << std::flush;
    ActivityVisible = false;
    ActivityRows = 0;
}

void Renderer::ClearActivity() const
{
    const std::lock_guard Lock(StreamMutex);
    ClearActivityLocked();
}

void Renderer::WriteResponsePrefixLocked() const
{
    if (Colored)
    {
        Stream << AccentColor;
    }
    Stream << (DetectUnicodeTerminal() ? "\xE2\x94\x82" : "|");
    if (Colored)
    {
        Stream << "\x1b[39m";
    }
    Stream << "    ";
    if (Colored)
    {
        Stream << TextColor;
    }
    ResponseColumn = 5;
    ResponseStarted = true;
    DrawResponseRightRailLocked();
}

void Renderer::DrawResponseRightRailLocked() const
{
    if (!Interactive || !ResponseStarted)
    {
        return;
    }
    const int Column = std::clamp(TerminalColumns() - 1, 20, 160);
    Stream << "\x1b[s\x1b[" << Column << 'G';
    if (Colored)
    {
        Stream << AccentColor;
    }
    Stream << (DetectUnicodeTerminal() ? "\xE2\x94\x82" : "|");
    if (Colored)
    {
        Stream << "\x1b[39m";
    }
    Stream << "\x1b[u";
    if (Colored)
    {
        Stream << TextColor;
    }
}

}

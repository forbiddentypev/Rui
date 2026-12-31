#include <PCH/PCH.h>

#include "Cli/Rendering/Renderer.h"

namespace Wryden
{

Renderer::Renderer(std::ostream& TargetStream)
    : Stream(TargetStream)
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

// Control characters are removed so model output cannot drive the terminal.
void Renderer::ShowToken(std::string_view Token) const
{
    const std::lock_guard Lock(StreamMutex);
    ClearActivityLocked();
    for (const char Character : Token)
    {
        const auto Byte = static_cast<unsigned char>(Character);
        if (Character == '\n' || Character == '\t' || (Byte >= 0x20 && Byte != 0x7F))
        {
            Stream << Character;
            ResponseHasOutput = true;
            ResponseEndsWithNewline = Character == '\n';
        }
    }
    Stream << std::flush;
}

void Renderer::FinishResponse() const
{
    const std::lock_guard Lock(StreamMutex);
    if (ResponseHasOutput && !ResponseEndsWithNewline)
    {
        Stream << '\n' << std::flush;
    }
    ResponseHasOutput = false;
    ResponseEndsWithNewline = false;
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

}

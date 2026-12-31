#include <PCH/PCH.h>

#include "Cli/Input/LineEditor.h"

#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

namespace Wryden
{

namespace
{

bool IsContinuation(char Byte)
{
    return (static_cast<unsigned char>(Byte) & 0xC0) == 0x80;
}

// Puts the terminal in raw input mode and restores it on destruction.
class RawMode
{
public:
    RawMode()
    {
        if (tcgetattr(STDIN_FILENO, &Saved) != 0)
        {
            return;
        }
        termios Raw = Saved;
        Raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO | ISIG | IEXTEN);
        Raw.c_iflag &= ~static_cast<tcflag_t>(IXON);
        Raw.c_cc[VMIN] = 1;
        Raw.c_cc[VTIME] = 0;
        Active = tcsetattr(STDIN_FILENO, TCSADRAIN, &Raw) == 0;
    }

    ~RawMode()
    {
        if (Active)
        {
            tcsetattr(STDIN_FILENO, TCSADRAIN, &Saved);
        }
    }

    RawMode(const RawMode&) = delete;
    RawMode& operator=(const RawMode&) = delete;

    bool IsActive() const
    {
        return Active;
    }

private:
    termios Saved {};
    bool Active = false;
};

std::optional<char> ReadByte()
{
    char Byte = 0;
    return read(STDIN_FILENO, &Byte, 1) == 1 ? std::optional<char>(Byte) : std::nullopt;
}

// The rest of an escape sequence, such as "[A". Empty for a lone Escape.
std::string ReadEscape()
{
    std::string Sequence;
    pollfd Input{STDIN_FILENO, POLLIN, 0};
    while (Sequence.size() < 16 && poll(&Input, 1, 30) > 0)
    {
        const auto Byte = ReadByte();
        if (!Byte)
        {
            break;
        }
        Sequence += *Byte;
        const bool Introducer = Sequence.size() == 1 && (*Byte == '[' || *Byte == 'O');
        if (!Introducer && *Byte >= 0x40 && *Byte <= 0x7E)
        {
            break;
        }
    }
    return Sequence;
}

// Draws the prompt block over the previous one and leaves the cursor in the box.
void Draw(const PromptView& View, bool Drawn)
{
    if (Drawn)
    {
        std::cout << "\x1b[" << View.CursorRow << "A";
    }
    std::cout << "\r\x1b[J";
    for (std::size_t Index = 0; Index < View.Lines.size(); ++Index)
    {
        std::cout << (Index == 0 ? "" : "\r\n") << View.Lines[Index];
    }
    const int Up = static_cast<int>(View.Lines.size()) - 1 - View.CursorRow;
    std::cout << "\x1b[" << Up << "A\r\x1b[" << View.CursorColumn << "C" << std::flush;
}

void Erase(int CursorRow)
{
    std::cout << "\x1b[" << CursorRow << "A\r\x1b[J" << std::flush;
}

}

void LineBuffer::Insert(std::string_view Bytes)
{
    Text.insert(Cursor, Bytes);
    Cursor += Bytes.size();
}

void LineBuffer::Left()
{
    while (Cursor > 0 && IsContinuation(Text[--Cursor]))
    {
    }
}

void LineBuffer::Right()
{
    if (Cursor < Text.size())
    {
        ++Cursor;
    }
    while (Cursor < Text.size() && IsContinuation(Text[Cursor]))
    {
        ++Cursor;
    }
}

void LineBuffer::Backspace()
{
    const std::size_t End = Cursor;
    Left();
    Text.erase(Cursor, End - Cursor);
}

void LineBuffer::Delete()
{
    const std::size_t Start = Cursor;
    Right();
    Text.erase(Start, Cursor - Start);
    Cursor = Start;
}

void LineBuffer::Home()
{
    Cursor = 0;
}

void LineBuffer::End()
{
    Cursor = Text.size();
}

void LineBuffer::Clear()
{
    Text.clear();
    Cursor = 0;
    HistoryIndex = History.size();
}

void LineBuffer::Previous()
{
    if (HistoryIndex == 0)
    {
        return;
    }
    if (HistoryIndex == History.size())
    {
        Draft = Text;
    }
    Text = History[--HistoryIndex];
    End();
}

void LineBuffer::Next()
{
    if (HistoryIndex >= History.size())
    {
        return;
    }
    ++HistoryIndex;
    Text = HistoryIndex == History.size() ? Draft : History[HistoryIndex];
    End();
}

std::vector<std::string> LineBuffer::Complete(const std::vector<std::string>& Commands)
{
    if (!Text.starts_with('/') || Text.find(' ') != std::string::npos || Cursor != Text.size())
    {
        return {};
    }
    std::vector<std::string> Matches;
    for (const std::string& Command : Commands)
    {
        if (Command.starts_with(Text))
        {
            Matches.push_back(Command);
        }
    }
    if (Matches.empty())
    {
        return {};
    }
    std::string Common = Matches.front();
    for (const std::string& Match : Matches)
    {
        std::size_t Length = 0;
        while (Length < Common.size() && Length < Match.size() && Common[Length] == Match[Length])
        {
            ++Length;
        }
        Common.resize(Length);
    }
    Text = Common;
    End();
    return Matches.size() > 1 ? Matches : std::vector<std::string>{};
}

std::string LineBuffer::Take()
{
    std::string Line = Text;
    if (!Line.empty() && (History.empty() || History.back() != Line))
    {
        History.push_back(Line);
    }
    Draft.clear();
    Clear();
    return Line;
}

const std::string& LineBuffer::GetText() const
{
    return Text;
}

std::size_t LineBuffer::GetCursor() const
{
    return Cursor;
}

std::optional<std::string> LineEditor::ReadLine(const PromptInfo& State,
                                                const std::vector<std::string>& Commands,
                                                const std::function<void()>& OnClear,
                                                bool Colored,
                                                const std::function<void()>& OnResize)
{
    const RawMode Mode;
    if (!Mode.IsActive())
    {
        return std::nullopt;
    }
    PromptInfo Info = State;
    bool Drawn = false;
    int CursorRow = 0;
    int LastColumns = 0;
    std::string Pending; // Bytes of a UTF-8 character still arriving.
    const auto Refresh = [&]()
    {
        Info.Input = Buffer.GetText();
        Info.Cursor = Buffer.GetCursor();
        const PromptView View = BuildPrompt(Info, TerminalColumns() - 1, Colored);
        Draw(View, Drawn);
        Drawn = true;
        CursorRow = View.CursorRow;
        LastColumns = TerminalColumns();
    };
    Refresh();

    while (true)
    {
        pollfd Input{STDIN_FILENO, POLLIN, 0};
        const int Ready = poll(&Input, 1, 120);
        if (Ready == 0)
        {
            if (TerminalColumns() != LastColumns)
            {
                if (OnResize)
                {
                    Erase(CursorRow);
                    OnResize();
                    Drawn = false;
                }
                Refresh();
            }
            continue;
        }
        if (Ready < 0)
        {
            continue;
        }
        const auto Read = ReadByte();
        if (!Read)
        {
            Erase(CursorRow);
            return std::nullopt;
        }
        const char Key = *Read;
        const auto Byte = static_cast<unsigned char>(Key);
        Info.Message = State.Message;
        if (Byte >= 0x80)
        {
            Pending += Key;
            const auto Lead = static_cast<unsigned char>(Pending.front());
            const std::size_t Length = Lead >= 0xF0 ? 4 : Lead >= 0xE0 ? 3 : Lead >= 0xC0 ? 2 : 1;
            if (Pending.size() < Length)
            {
                continue;
            }
            if (Length > 1)
            {
                Buffer.Insert(Pending);
            }
            Pending.clear();
        }
        else if (Key == '\r' || Key == '\n')
        {
            Erase(CursorRow);
            return Buffer.Take();
        }
        else if (Key == '\t')
        {
            const auto Matches = Buffer.Complete(Commands);
            if (!Matches.empty())
            {
                Info.Message.clear();
                for (const std::string& Match : Matches)
                {
                    Info.Message += Match + " ";
                }
            }
        }
        else if (Key == 0x03) // Ctrl+C
        {
            Buffer.Clear();
        }
        else if (Key == 0x04) // Ctrl+D
        {
            Erase(CursorRow);
            OnClear();
            Drawn = false;
        }
        else if (Key == 0x7F || Key == 0x08)
        {
            Buffer.Backspace();
        }
        else if (Key == 0x01) // Ctrl+A
        {
            Buffer.Home();
        }
        else if (Key == 0x05) // Ctrl+E
        {
            Buffer.End();
        }
        else if (Key == 0x1B)
        {
            const std::string Sequence = ReadEscape();
            const std::string_view Code = Sequence.size() > 1 ? std::string_view(Sequence).substr(1) : "";
            if (Code == "A")
            {
                Buffer.Previous();
            }
            else if (Code == "B")
            {
                Buffer.Next();
            }
            else if (Code == "C")
            {
                Buffer.Right();
            }
            else if (Code == "D")
            {
                Buffer.Left();
            }
            else if (Code == "H" || Code == "1~")
            {
                Buffer.Home();
            }
            else if (Code == "F" || Code == "4~")
            {
                Buffer.End();
            }
            else if (Code == "3~")
            {
                Buffer.Delete();
            }
        }
        else if (Byte >= 0x20)
        {
            Buffer.Insert(std::string_view(&Key, 1));
        }
        Refresh();
    }
}

int TerminalColumns()
{
    winsize Size {};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &Size) == 0 && Size.ws_col > 0)
    {
        return Size.ws_col;
    }
    return 80;
}

}

#include <PCH/PCH.h>

#include "Cli/Rendering/Canvas.h"
#include "Cli/Rendering/Motion.h"

namespace Wryden
{

namespace
{

struct Glyph
{
    std::string_view Bytes;
    int Width = 0;
};

// Takes the next UTF-8 character off the front of Text.
Glyph NextGlyph(std::string_view& Text)
{
    const auto Lead = static_cast<unsigned char>(Text.front());
    std::size_t Length = 1;
    char32_t Code = Lead;
    if ((Lead & 0xE0) == 0xC0)
    {
        Length = 2;
        Code = Lead & 0x1F;
    }
    else if ((Lead & 0xF0) == 0xE0)
    {
        Length = 3;
        Code = Lead & 0x0F;
    }
    else if ((Lead & 0xF8) == 0xF0)
    {
        Length = 4;
        Code = Lead & 0x07;
    }
    bool Valid = Length <= Text.size() && (Lead < 0x80 || Length > 1);
    for (std::size_t Index = 1; Valid && Index < Length; ++Index)
    {
        const auto Byte = static_cast<unsigned char>(Text[Index]);
        Valid = (Byte & 0xC0) == 0x80;
        Code = (Code << 6) | (Byte & 0x3F);
    }
    if (!Valid)
    {
        Text.remove_prefix(1);
        return {};
    }
    const std::string_view Bytes = Text.substr(0, Length);
    Text.remove_prefix(Length);
    if (Code < 0x20 || (Code >= 0x7F && Code < 0xA0) || (Code >= 0x300 && Code < 0x370) ||
        (Code >= 0x200B && Code <= 0x200F) || (Code >= 0xFE00 && Code <= 0xFE0F))
    {
        return {};
    }
    const bool Wide = Code == 0x26A1 || Code == 0x2B50 || (Code >= 0x1100 && Code <= 0x115F) ||
                      (Code >= 0x2E80 && Code <= 0xA4CF) || (Code >= 0xAC00 && Code <= 0xD7A3) ||
                      (Code >= 0xF900 && Code <= 0xFAFF) || (Code >= 0xFF00 && Code <= 0xFF60) ||
                      (Code >= 0x1F300 && Code <= 0x1FAFF) || (Code >= 0x20000 && Code <= 0x3FFFD);
    return {Bytes, Wide ? 2 : 1};
}

std::string_view Escape(Color Paint)
{
    switch (Paint)
    {
    case Color::Text:
        return "\x1b[38;2;216;216;242m";
    case Color::Accent:
        return "\x1b[38;2;37;143;145m";
    case Color::Dim:
        return "\x1b[38;2;118;116;145m";
    case Color::Border:
        return "\x1b[38;2;55;122;124m";
    case Color::Green:
        return "\x1b[38;2;88;214;110m";
    case Color::Gold:
        return "\x1b[38;2;245;200;66m";
    case Color::Red:
        return "\x1b[38;2;240;90;100m";
    }
    return "";
}

}

int DisplayWidth(std::string_view Text)
{
    int Width = 0;
    while (!Text.empty())
    {
        Width += NextGlyph(Text).Width;
    }
    return Width;
}

Canvas::Canvas(int Columns, int Rows)
    : Width(std::max(Columns, 0))
    , Height(std::max(Rows, 0))
    , Unicode(DetectUnicodeTerminal())
    , Cells(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height))
{
}

void Canvas::Put(int Column, int Row, std::string_view Glyph, Color Paint)
{
    if (Column < 0 || Column >= Width || Row < 0 || Row >= Height)
    {
        return;
    }
    Cell& Target = Cells[static_cast<std::size_t>(Row * Width + Column)];
    Target.Glyph = Glyph;
    Target.Paint = Paint;
}

int Canvas::Write(int Column, int Row, std::string_view Text, Color Paint)
{
    while (!Text.empty())
    {
        const Glyph Next = NextGlyph(Text);
        if (Next.Width == 0)
        {
            continue;
        }
        if (Column + Next.Width > Width)
        {
            break;
        }
        Put(Column, Row, Next.Bytes, Paint);
        if (Next.Width == 2)
        {
            Put(Column + 1, Row, "", Paint);
        }
        Column += Next.Width;
    }
    return Column;
}

void Canvas::Horizontal(int Column, int Row, int Length, Color Paint)
{
    for (int Offset = 0; Offset < Length; ++Offset)
    {
        Put(Column + Offset, Row, Unicode ? "\xE2\x94\x80" : "-", Paint);
    }
}

void Canvas::Vertical(int Column, int Row, int Length, Color Paint)
{
    for (int Offset = 0; Offset < Length; ++Offset)
    {
        Put(Column, Row + Offset, Unicode ? "\xE2\x94\x82" : "|", Paint);
    }
}

void Canvas::Box(int Column, int Row, int BoxWidth, int BoxHeight, Color Paint)
{
    const int Right = Column + BoxWidth - 1;
    const int Bottom = Row + BoxHeight - 1;
    Horizontal(Column + 1, Row, BoxWidth - 2, Paint);
    Horizontal(Column + 1, Bottom, BoxWidth - 2, Paint);
    Vertical(Column, Row + 1, BoxHeight - 2, Paint);
    Vertical(Right, Row + 1, BoxHeight - 2, Paint);
    Put(Column, Row, Unicode ? "\xE2\x95\xAD" : "+", Paint);
    Put(Right, Row, Unicode ? "\xE2\x95\xAE" : "+", Paint);
    Put(Column, Bottom, Unicode ? "\xE2\x95\xB0" : "+", Paint);
    Put(Right, Bottom, Unicode ? "\xE2\x95\xAF" : "+", Paint);
}

std::vector<std::string> Canvas::Lines(bool Colored) const
{
    std::vector<std::string> Result;
    for (int Row = 0; Row < Height; ++Row)
    {
        int End = Width;
        while (End > 0 && Cells[static_cast<std::size_t>(Row * Width + End - 1)].Glyph == " ")
        {
            --End;
        }
        std::string Line;
        std::optional<Color> Current;
        for (int Column = 0; Column < End; ++Column)
        {
            const Cell& Source = Cells[static_cast<std::size_t>(Row * Width + Column)];
            if (Colored && Source.Glyph != " " && Current != Source.Paint)
            {
                Current = Source.Paint;
                Line += Escape(Source.Paint);
            }
            Line += Source.Glyph;
        }
        if (Current)
        {
            Line += "\x1b[39m";
        }
        Result.push_back(std::move(Line));
    }
    return Result;
}

}

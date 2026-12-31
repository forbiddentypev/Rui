#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

enum class Color
{
    Text,
    Accent,
    Dim,
    Border,
    Green,
    Gold,
    Red
};

// A grid of terminal cells. Anything drawn outside it is clipped.
class Canvas
{
public:
    Canvas(int Columns, int Rows);

    // Draws UTF-8 text and returns the column after it. Control characters are dropped.
    int Write(int Column, int Row, std::string_view Text, Color Paint = Color::Text);
    void Box(int Column, int Row, int Width, int Height, Color Paint = Color::Border);
    void Horizontal(int Column, int Row, int Width, Color Paint = Color::Border);
    void Vertical(int Column, int Row, int Height, Color Paint = Color::Border);

    // One string per row, with colour escape codes only when Colored is true.
    std::vector<std::string> Lines(bool Colored) const;

private:
    struct Cell
    {
        std::string Glyph = " "; // Empty for the second half of a wide glyph.
        Color Paint = Color::Text;
    };

    void Put(int Column, int Row, std::string_view Glyph, Color Paint);

    int Width;
    int Height;
    bool Unicode;
    std::vector<Cell> Cells;
};

// Number of terminal columns the text occupies.
int DisplayWidth(std::string_view Text);

}

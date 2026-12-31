#pragma once

#include <PCH/PCH.h>

#include "Cli/Rendering/Screens.h"

namespace Wryden
{

// The editable input line and its history, independent of the terminal.
class LineBuffer
{
public:
    void Insert(std::string_view Bytes);
    void Backspace();
    void Delete();
    void Left();
    void Right();
    void Home();
    void End();
    void Clear();
    void Previous();
    void Next();
    // Completes a command name. Returns the candidates when several match.
    std::vector<std::string> Complete(const std::vector<std::string>& Commands);
    // Returns the line, remembers it and starts an empty one.
    std::string Take();

    const std::string& GetText() const;
    std::size_t GetCursor() const;

private:
    std::string Text;
    std::string Draft;
    std::size_t Cursor = 0;
    std::vector<std::string> History;
    std::size_t HistoryIndex = 0;
};

// Reads lines inside the bordered input box of an interactive terminal.
class LineEditor
{
public:
    // Returns nothing when the input is closed. OnClear runs on Ctrl+D.
    std::optional<std::string> ReadLine(const PromptInfo& State,
                                        const std::vector<std::string>& Commands,
                                        const std::function<void()>& OnClear,
                                        bool Colored,
                                        const std::function<void()>& OnResize = {});

private:
    LineBuffer Buffer;
};

int TerminalColumns();

}

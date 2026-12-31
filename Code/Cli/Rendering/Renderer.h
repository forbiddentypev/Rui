#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

class Renderer
{
public:
    explicit Renderer(std::ostream& TargetStream);

    void ShowBanner(std::string_view Version) const;
    void ShowPrompt() const;
    void ShowToken(std::string_view Token) const;
    void FinishResponse() const;
    void ShowLine(std::string_view Text) const;
    void ShowActivityFrame(const std::vector<std::string>& Lines) const;
    void ClearActivity() const;

private:
    void ClearActivityLocked() const;

    std::ostream& Stream;
    mutable std::mutex StreamMutex;
    mutable bool ActivityVisible = false;
    mutable std::size_t ActivityRows = 0;
    mutable bool ResponseHasOutput = false;
    mutable bool ResponseEndsWithNewline = false;
};

}

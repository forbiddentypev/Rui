#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

class Renderer
{
public:
    explicit Renderer(std::ostream& TargetStream, bool UseColor = false, bool IsInteractive = false);

    void ShowBanner(std::string_view Version) const;
    void ShowPrompt() const;
    void ShowUserMessage(std::string_view Text) const;
    void ShowAssistantMessage(std::string_view Text) const;
    void ShowToken(std::string_view Token) const;
    void FinishResponse() const;
    void ShowLine(std::string_view Text) const;
    void ShowActivityFrame(const std::vector<std::string>& Lines) const;
    void ClearActivity() const;

private:
    void ClearActivityLocked() const;
    void WriteResponsePrefixLocked() const;
    void DrawResponseRightRailLocked() const;

    std::ostream& Stream;
    bool Colored;
    bool Interactive;
    mutable std::mutex StreamMutex;
    mutable bool ActivityVisible = false;
    mutable std::size_t ActivityRows = 0;
    mutable bool ResponseStarted = false;
    mutable bool ResponseHasOutput = false;
    mutable bool ResponseEndsWithNewline = false;
    mutable int ResponseColumn = 0;
};

}

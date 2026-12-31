#pragma once

#include <PCH/PCH.h>

namespace Rui
{

class Renderer
{
public:
    explicit Renderer(std::ostream& TargetStream);

    void ShowBanner(std::string_view Version) const;
    void ShowPrompt() const;
    void ShowToken(std::string_view Token) const;
    void ShowLine(std::string_view Text) const;
    void ShowActivityFrame(const std::vector<std::string>& Lines) const;
    void FinishActivity() const;

private:
    void FinishActivityLocked() const;

    std::ostream& Stream;
    mutable std::mutex StreamMutex;
    mutable bool ActivityVisible = false;
    mutable std::size_t ActivityRows = 0;
};

}

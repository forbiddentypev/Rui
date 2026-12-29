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

private:
    std::ostream& Stream;
};

}

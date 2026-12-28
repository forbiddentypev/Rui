#include <PCH/PCH.h>

#include "Cli/Rendering/Renderer.h"

namespace Rui
{

Renderer::Renderer(std::ostream& TargetStream)
    : Stream(TargetStream)
{
}

void Renderer::ShowBanner(std::string_view Version) const
{
    Stream << "Rui " << Version << "\nType /help for commands.\n";
}

void Renderer::ShowPrompt() const
{
    Stream << "rui> " << std::flush;
}

void Renderer::ShowLine(std::string_view Text) const
{
    Stream << Text << '\n';
}

}

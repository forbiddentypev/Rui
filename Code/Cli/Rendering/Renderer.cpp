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
    Stream << "Wryden " << Version << "\nType /help for commands.\n";
}

void Renderer::ShowPrompt() const
{
    Stream << "wryden> " << std::flush;
}

// Control characters are removed so model output cannot drive the terminal.
void Renderer::ShowToken(std::string_view Token) const
{
    for (const char Character : Token)
    {
        const auto Byte = static_cast<unsigned char>(Character);
        if (Character == '\n' || Character == '\t' || (Byte >= 0x20 && Byte != 0x7F))
        {
            Stream << Character;
        }
    }
    Stream << std::flush;
}

void Renderer::ShowLine(std::string_view Text) const
{
    Stream << Text << '\n';
}

}

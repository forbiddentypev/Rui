#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Cli/Application/Application.h"
#include "Cli/Commands/CommandDispatcher.h"
#include "Cli/Rendering/Renderer.h"

namespace Rui
{

namespace
{

int RunInteractive()
{
    const Renderer Output(std::cout);
    Output.ShowBanner(GetVersion());

    std::string Line;
    while (true)
    {
        Output.ShowPrompt();
        if (!std::getline(std::cin, Line))
        {
            Output.ShowLine("");
            return 0;
        }

        const CommandResult Result = DispatchCommand(Line);
        if (!Result.Output.empty())
        {
            Output.ShowLine(Result.Output);
        }
        if (Result.ShouldExit)
        {
            return 0;
        }
    }
}

}

int RunApplication(int ArgumentCount, const char* const* Arguments)
{
    if (ArgumentCount <= 1)
    {
        return RunInteractive();
    }

    const std::string_view Option = Arguments[1];
    if (ArgumentCount == 2 && Option == "--version")
    {
        std::cout << "Rui " << GetVersion() << '\n';
        return 0;
    }
    if (ArgumentCount == 2 && Option == "--help")
    {
        std::cout << "Usage: Rui [--help | --version]\n";
        return 0;
    }

    std::cerr << "Unknown arguments. Run 'Rui --help'.\n";
    return 2;
}

}

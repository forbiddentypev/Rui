#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

// Runs the CLI with the program arguments and returns the exit code.
int RunApplication(int ArgumentCount, const char* const* Arguments);

}

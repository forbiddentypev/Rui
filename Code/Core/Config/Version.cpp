#include <PCH/PCH.h>

#include "Core/Config/Version.h"

namespace Wryden
{

std::string_view GetVersion()
{
    return WrydenVersionText;
}

}

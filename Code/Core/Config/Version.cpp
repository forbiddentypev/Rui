#include <PCH/PCH.h>

#include "Core/Config/Version.h"

namespace Rui
{

std::string_view GetVersion()
{
    return RuiVersionText;
}

}

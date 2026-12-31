#include <PCH/PCH.h>

#include "Core/Config/DataDirectory.h"

namespace Rui
{

namespace
{

bool HasValue(const char* Value)
{
    return Value != nullptr && *Value != '\0';
}

}

DataDirectoryResult GetDataDirectory()
{
    DataDirectoryResult Result;

    const char* WrydenHome = std::getenv("WRYDEN_HOME");
    if (HasValue(WrydenHome))
    {
        Result.Succeeded = true;
        Result.Path = std::filesystem::path(WrydenHome);
        return Result;
    }

    const char* LegacyRuiHome = std::getenv("RUI_HOME");
    if (HasValue(LegacyRuiHome))
    {
        Result.Succeeded = true;
        Result.Path = std::filesystem::path(LegacyRuiHome);
        return Result;
    }

    const char* Home = std::getenv("HOME");
    if (HasValue(Home))
    {
        Result.Succeeded = true;
        Result.Path = std::filesystem::path(Home) / ".wryden";
        return Result;
    }

    Result.Error = "Could not determine the Wryden data directory. Set WRYDEN_HOME or HOME.";
    return Result;
}

}

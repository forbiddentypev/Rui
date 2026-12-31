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

    const char* RuiHome = std::getenv("RUI_HOME");
    if (HasValue(RuiHome))
    {
        Result.Succeeded = true;
        Result.Path = std::filesystem::path(RuiHome);
        return Result;
    }

    const char* Home = std::getenv("HOME");
    if (HasValue(Home))
    {
        Result.Succeeded = true;
        Result.Path = std::filesystem::path(Home) / ".rui";
        return Result;
    }

    Result.Error = "Could not determine the Rui data directory. Set RUI_HOME or HOME.";
    return Result;
}

}

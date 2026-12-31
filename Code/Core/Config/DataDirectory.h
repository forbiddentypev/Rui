#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

struct DataDirectoryResult
{
    bool Succeeded = false;
    std::filesystem::path Path;
    std::string Error;
};

DataDirectoryResult GetDataDirectory();

}

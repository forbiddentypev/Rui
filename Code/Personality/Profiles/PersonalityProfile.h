#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

class PersonalityProfile
{
public:
    explicit PersonalityProfile(std::filesystem::path Directory);
    bool Load(std::string& Instructions, std::string& Error) const;
    bool Save(std::string_view Instructions, std::string& Error) const;
    std::filesystem::path GetFile() const;

private:
    std::filesystem::path Directory;
};

}

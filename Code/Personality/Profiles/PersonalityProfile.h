#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

struct PersonalityProfileEntry
{
    std::string Id;
    std::string Name;
    std::string Description;
    std::string Instructions;
    bool Active = false;
};

class PersonalityProfile
{
public:
    explicit PersonalityProfile(std::filesystem::path Directory);
    bool Load(std::string& Instructions, std::string& Error) const;
    bool Save(std::string_view Instructions, std::string& Error) const;
    std::filesystem::path GetFile() const;
    std::vector<PersonalityProfileEntry> List(std::string& Error) const;
    bool Get(std::string_view Id, PersonalityProfileEntry& Profile, std::string& Error) const;
    bool Create(const PersonalityProfileEntry& Profile, std::string& Error);
    bool Update(std::string_view Id, const PersonalityProfileEntry& Profile, std::string& Error);
    bool Delete(std::string_view Id, std::string& Error);
    bool Select(std::string_view Id, std::string& Error);

private:
    std::filesystem::path Directory;
};

}

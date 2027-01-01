#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

struct SkillMetadata
{
    std::string Name;
    std::string Description;
};

class SkillLoader
{
public:
    explicit SkillLoader(std::filesystem::path Directory);
    std::vector<SkillMetadata> Discover(std::string& Error) const;
    bool Load(std::string_view Name, std::string& Instructions, std::string& Error) const;
    bool Activate(std::string_view Name, std::string& Instructions, std::string& Error);
    void Deactivate();
    const std::string& ActiveName() const;
    bool IsValidName(std::string_view Name) const;

private:
    std::filesystem::path Directory;
    std::string ActiveNameValue;
};

}

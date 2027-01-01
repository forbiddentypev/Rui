#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

struct ProjectEntry
{
    std::string Id;
    std::string Name;
    std::string Description;
    std::vector<std::string> ChatIds;
};

class ProjectStore
{
public:
    explicit ProjectStore(std::filesystem::path Directory);
    std::vector<ProjectEntry> List(std::string& Error) const;
    bool Create(const ProjectEntry& Project, std::string& Error);
    bool Update(std::string_view Id, const ProjectEntry& Project, std::string& Error);
    bool Delete(std::string_view Id, std::string& Error);

private:
    std::filesystem::path Directory;
};

}

#include <PCH/PCH.h>

#include "Projects/Projects.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

namespace
{
std::filesystem::path File(const std::filesystem::path& Directory)
{
    return Directory / "Projects.json";
}

nlohmann::json ToJson(const ProjectEntry& Project)
{
    nlohmann::json Json = {
        {"id", Project.Id},
        {"name", Project.Name},
        {"description", Project.Description},
        {"chatIds", Project.ChatIds}
    };
    return Json;
}

bool FromJson(const nlohmann::json& Json, ProjectEntry& Project)
{
    if (!Json.is_object() || !Json.contains("id") || !Json["id"].is_string() ||
        !Json.contains("name") || !Json["name"].is_string())
    {
        return false;
    }
    Project.Id = Json["id"].get<std::string>();
    Project.Name = Json["name"].get<std::string>();
    Project.Description = Json.value("description", std::string());
    if (Json.contains("chatIds") && Json["chatIds"].is_array())
    {
        for (const auto& ChatId : Json["chatIds"])
        {
            if (ChatId.is_string())
            {
                Project.ChatIds.push_back(ChatId.get<std::string>());
            }
        }
    }
    return true;
}

bool Rewrite(const std::filesystem::path& Directory,
             const std::vector<ProjectEntry>& Projects,
             std::string& Error)
{
    std::error_code FileError;
    std::filesystem::create_directories(Directory, FileError);
    if (FileError)
    {
        Error = FileError.message();
        return false;
    }
    nlohmann::json Json = nlohmann::json::array();
    for (const ProjectEntry& Project : Projects)
    {
        Json.push_back(ToJson(Project));
    }
    std::ofstream Output(File(Directory), std::ios::trunc);
    if (!Output)
    {
        Error = "Could not write project storage.";
        return false;
    }
    Output << Json.dump(2) << '\n';
    return static_cast<bool>(Output);
}
}

ProjectStore::ProjectStore(std::filesystem::path StorageDirectory)
    : Directory(std::move(StorageDirectory)) {}

std::vector<ProjectEntry> ProjectStore::List(std::string& Error) const
{
    Error.clear();
    std::vector<ProjectEntry> Projects;
    std::ifstream Input(File(Directory));
    if (!Input)
    {
        if (!std::filesystem::exists(File(Directory)))
        {
            return Projects;
        }
        Error = "Could not open project storage.";
        return Projects;
    }
    const nlohmann::json Json = nlohmann::json::parse(Input, nullptr, false);
    if (!Json.is_array())
    {
        Error = "Project storage is invalid.";
        return Projects;
    }
    for (const nlohmann::json& Item : Json)
    {
        ProjectEntry Project;
        if (FromJson(Item, Project))
        {
            Projects.push_back(std::move(Project));
        }
    }
    return Projects;
}

bool ProjectStore::Create(const ProjectEntry& Project, std::string& Error)
{
    Error.clear();
    if (Project.Id.empty() || Project.Name.empty())
    {
        Error = "Project identifier and name are required.";
        return false;
    }
    std::vector<ProjectEntry> Projects = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    for (const ProjectEntry& Existing : Projects)
    {
        if (Existing.Id == Project.Id)
        {
            Error = "A project with this identifier already exists.";
            return false;
        }
    }
    Projects.push_back(Project);
    return Rewrite(Directory, Projects, Error);
}

bool ProjectStore::Update(std::string_view Id,
                          const ProjectEntry& Project,
                          std::string& Error)
{
    Error.clear();
    std::vector<ProjectEntry> Projects = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    for (ProjectEntry& Existing : Projects)
    {
        if (Existing.Id == Id)
        {
            ProjectEntry Updated = Project;
            Updated.Id = Existing.Id;
            Existing = std::move(Updated);
            return Rewrite(Directory, Projects, Error);
        }
    }
    Error = "Project not found.";
    return false;
}

bool ProjectStore::Delete(std::string_view Id, std::string& Error)
{
    Error.clear();
    std::vector<ProjectEntry> Projects = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    const auto OriginalSize = Projects.size();
    Projects.erase(std::remove_if(Projects.begin(), Projects.end(),
                                  [Id](const ProjectEntry& Project)
                                  {
                                      return Project.Id == Id;
                                  }),
                   Projects.end());
    if (Projects.size() == OriginalSize)
    {
        Error = "Project not found.";
        return false;
    }
    return Rewrite(Directory, Projects, Error);
}

}

#include <PCH/PCH.h>

#include "Skills/Loader/SkillLoader.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

SkillLoader::SkillLoader(std::filesystem::path Directory) : Directory(std::move(Directory)) {}

std::vector<SkillMetadata> SkillLoader::Discover(std::string& Error) const
{
    Error.clear();
    std::vector<SkillMetadata> Result;
    std::error_code FileError;
    if (!std::filesystem::exists(Directory, FileError))
    {
        return Result;
    }
    for (const auto& Entry : std::filesystem::directory_iterator(Directory, FileError))
    {
        if (!Entry.is_directory())
        {
            continue;
        }
        const auto MetadataFile = Entry.path() / "skill.json";
        std::ifstream Input(MetadataFile);
        if (!Input)
        {
            continue;
        }
        const auto Json = nlohmann::json::parse(Input, nullptr, false);
        if (Json.is_object() && Json.contains("name") && Json["name"].is_string())
        {
            SkillMetadata Metadata;
            Metadata.Name = Json["name"].get<std::string>();
            if (Json.contains("description") && Json["description"].is_string())
            {
                Metadata.Description = Json["description"].get<std::string>();
            }
            Result.push_back(std::move(Metadata));
        }
    }
    if (FileError)
    {
        Error = "Could not discover skills: " + FileError.message();
    }
    return Result;
}

bool SkillLoader::Load(std::string_view Name, std::string& Instructions, std::string& Error) const
{
    Instructions.clear();
    if (!IsValidName(Name))
    {
        Error = "Invalid skill name.";
        return false;
    }
    const auto SkillDirectory = Directory / std::string(Name);
    std::ifstream Input(SkillDirectory / "instructions.md");
    if (!Input)
    {
        Error = "Skill not found: " + std::string(Name);
        return false;
    }
    Instructions.assign(std::istreambuf_iterator<char>(Input),
                        std::istreambuf_iterator<char>());
    return true;
}

bool SkillLoader::Activate(std::string_view Name, std::string& Instructions, std::string& Error)
{
    if (!Load(Name, Instructions, Error))
    {
        return false;
    }
    ActiveNameValue = std::string(Name);
    return true;
}

void SkillLoader::Deactivate()
{
    ActiveNameValue.clear();
}

const std::string& SkillLoader::ActiveName() const
{
    return ActiveNameValue;
}

bool SkillLoader::IsValidName(std::string_view Name) const
{
    if (Name.empty())
    {
        return false;
    }
    for (char Character : Name)
    {
        if (Character == '/' || Character == '\\' || Character == '\0')
        {
            return false;
        }
    }
    return Name != "." && Name != "..";
}

}

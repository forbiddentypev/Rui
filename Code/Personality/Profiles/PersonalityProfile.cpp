#include <PCH/PCH.h>

#include "Personality/Profiles/PersonalityProfile.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

PersonalityProfile::PersonalityProfile(std::filesystem::path Directory)
    : Directory(std::move(Directory)) {}

std::filesystem::path PersonalityProfile::GetFile() const
{
    return Directory / "personality.json";
}

bool PersonalityProfile::Load(std::string& Instructions, std::string& Error) const
{
    Instructions.clear();
    std::ifstream Input(GetFile());
    if (!Input)
    {
        if (!std::filesystem::exists(GetFile()))
        {
            return true;
        }
        Error = "Could not open personality configuration.";
        return false;
    }
    nlohmann::json Json = nlohmann::json::parse(Input, nullptr, false);
    if (!Json.is_object() || !Json.contains("instructions") || !Json["instructions"].is_string())
    {
        Error = "Personality configuration is invalid.";
        return false;
    }
    Instructions = Json["instructions"].get<std::string>();
    return true;
}

bool PersonalityProfile::Save(std::string_view Instructions, std::string& Error) const
{
    std::error_code FileError;
    std::filesystem::create_directories(Directory, FileError);
    if (FileError)
    {
        Error = FileError.message();
        return false;
    }
    std::ofstream Output(GetFile());
    if (!Output)
    {
        Error = "Could not write personality configuration.";
        return false;
    }
    nlohmann::json Json = {{"instructions", std::string(Instructions)}};
    Output << Json.dump(2) << '\n';
    return static_cast<bool>(Output);
}

}

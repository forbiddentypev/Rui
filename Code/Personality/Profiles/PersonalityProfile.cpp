#include <PCH/PCH.h>

#include "Personality/Profiles/PersonalityProfile.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

namespace
{

std::filesystem::path ProfilesFile(const std::filesystem::path& Directory)
{
    return Directory / "personality-profiles.json";
}

nlohmann::json ToJson(const PersonalityProfileEntry& Profile)
{
    return {
        {"id", Profile.Id},
        {"name", Profile.Name},
        {"description", Profile.Description},
        {"instructions", Profile.Instructions},
        {"active", Profile.Active}
    };
}

bool FromJson(const nlohmann::json& Json, PersonalityProfileEntry& Profile)
{
    if (!Json.is_object() || !Json.contains("id") || !Json["id"].is_string() ||
        !Json.contains("name") || !Json["name"].is_string() ||
        !Json.contains("instructions") || !Json["instructions"].is_string())
    {
        return false;
    }
    Profile.Id = Json["id"].get<std::string>();
    Profile.Name = Json["name"].get<std::string>();
    Profile.Description = Json.value("description", std::string());
    Profile.Instructions = Json["instructions"].get<std::string>();
    Profile.Active = Json.value("active", false);
    return true;
}

std::string DefaultProfileId()
{
    return "wryden-default";
}

PersonalityProfileEntry DefaultProfile()
{
    return {DefaultProfileId(), "Wryden", "The default Wryden personality.",
            "Be helpful, clear, practical, and concise. Use the user's preferred language.",
            true};
}

bool RewriteProfiles(const std::filesystem::path& Directory,
                     const std::vector<PersonalityProfileEntry>& Profiles,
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
    for (const PersonalityProfileEntry& Profile : Profiles)
    {
        Json.push_back(ToJson(Profile));
    }
    std::ofstream Output(ProfilesFile(Directory), std::ios::trunc);
    if (!Output)
    {
        Error = "Could not write personality profiles.";
        return false;
    }
    Output << Json.dump(2) << '\n';
    if (!Output)
    {
        Error = "Could not complete personality profile update.";
        return false;
    }
    return true;
}

}

PersonalityProfile::PersonalityProfile(std::filesystem::path ProfileDirectory)
    : Directory(std::move(ProfileDirectory)) {}

std::filesystem::path PersonalityProfile::GetFile() const
{
    return Directory / "personality.json";
}

bool PersonalityProfile::Load(std::string& Instructions, std::string& Error) const
{
    Error.clear();
    const auto Profiles = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    for (const PersonalityProfileEntry& Profile : Profiles)
    {
        if (Profile.Active)
        {
            Instructions = Profile.Instructions;
            return true;
        }
    }
    Instructions = Profiles.empty() ? DefaultProfile().Instructions : Profiles.front().Instructions;
    return true;
}

bool PersonalityProfile::Save(std::string_view Instructions, std::string& Error) const
{
    Error.clear();
    std::vector<PersonalityProfileEntry> Profiles = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    for (PersonalityProfileEntry& Profile : Profiles)
    {
        if (Profile.Active)
        {
            Profile.Instructions = std::string(Instructions);
            return RewriteProfiles(Directory, Profiles, Error);
        }
    }
    PersonalityProfileEntry Profile = DefaultProfile();
    Profile.Instructions = std::string(Instructions);
    Profiles.push_back(Profile);
    return RewriteProfiles(Directory, Profiles, Error);
}

std::vector<PersonalityProfileEntry> PersonalityProfile::List(std::string& Error) const
{
    Error.clear();
    std::vector<PersonalityProfileEntry> Profiles;
    if (std::filesystem::exists(ProfilesFile(Directory)))
    {
        std::ifstream Input(ProfilesFile(Directory));
        if (!Input)
        {
            Error = "Could not open personality profiles.";
            return Profiles;
        }
        const nlohmann::json Json = nlohmann::json::parse(Input, nullptr, false);
        if (!Json.is_array())
        {
            Error = "Personality profiles configuration is invalid.";
            return Profiles;
        }
        for (const nlohmann::json& Item : Json)
        {
            PersonalityProfileEntry Profile;
            if (FromJson(Item, Profile))
            {
                Profiles.push_back(std::move(Profile));
            }
        }
        return Profiles;
    }

    std::ifstream Legacy(GetFile());
    if (Legacy)
    {
        const nlohmann::json Json = nlohmann::json::parse(Legacy, nullptr, false);
        if (Json.is_object() && Json.contains("instructions") && Json["instructions"].is_string())
        {
            PersonalityProfileEntry Profile = DefaultProfile();
            Profile.Instructions = Json["instructions"].get<std::string>();
            Profiles.push_back(Profile);
            return Profiles;
        }
    }
    Profiles.push_back(DefaultProfile());
    return Profiles;
}

bool PersonalityProfile::Get(std::string_view Id, PersonalityProfileEntry& Profile,
                            std::string& Error) const
{
    for (const PersonalityProfileEntry& Item : List(Error))
    {
        if (!Error.empty())
        {
            return false;
        }
        if (Item.Id == Id)
        {
            Profile = Item;
            return true;
        }
    }
    Error = "Personality profile not found.";
    return false;
}

bool PersonalityProfile::Create(const PersonalityProfileEntry& Profile, std::string& Error)
{
    Error.clear();
    if (Profile.Id.empty() || Profile.Name.empty() || Profile.Instructions.empty())
    {
        Error = "Profile identifier, name and instructions are required.";
        return false;
    }
    std::vector<PersonalityProfileEntry> Profiles = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    for (const PersonalityProfileEntry& Existing : Profiles)
    {
        if (Existing.Id == Profile.Id)
        {
            Error = "A personality profile with this identifier already exists.";
            return false;
        }
    }
    PersonalityProfileEntry Created = Profile;
    if (Created.Active)
    {
        for (PersonalityProfileEntry& Existing : Profiles)
        {
            Existing.Active = false;
        }
    }
    Profiles.push_back(std::move(Created));
    return RewriteProfiles(Directory, Profiles, Error);
}

bool PersonalityProfile::Update(std::string_view Id, const PersonalityProfileEntry& Profile,
                                std::string& Error)
{
    Error.clear();
    std::vector<PersonalityProfileEntry> Profiles = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    for (PersonalityProfileEntry& Existing : Profiles)
    {
        if (Existing.Id == Id)
        {
            PersonalityProfileEntry Updated = Profile;
            Updated.Id = Existing.Id;
            if (Updated.Active)
            {
                for (PersonalityProfileEntry& Item : Profiles)
                {
                    Item.Active = false;
                }
            }
            Existing = std::move(Updated);
            return RewriteProfiles(Directory, Profiles, Error);
        }
    }
    Error = "Personality profile not found.";
    return false;
}

bool PersonalityProfile::Delete(std::string_view Id, std::string& Error)
{
    Error.clear();
    std::vector<PersonalityProfileEntry> Profiles = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    bool Found = false;
    bool DeletedActive = false;
    Profiles.erase(std::remove_if(Profiles.begin(), Profiles.end(),
                                  [&Found, &DeletedActive, Id](PersonalityProfileEntry& Profile)
                                  {
                                      if (Profile.Id == Id)
                                      {
                                          Found = true;
                                          DeletedActive = Profile.Active;
                                          return true;
                                      }
                                      return false;
                                  }),
                   Profiles.end());
    if (!Found)
    {
        Error = "Personality profile not found.";
        return false;
    }
    if (DeletedActive && !Profiles.empty())
    {
        Profiles.front().Active = true;
    }
    if (Profiles.empty())
    {
        Profiles.push_back(DefaultProfile());
    }
    return RewriteProfiles(Directory, Profiles, Error);
}

bool PersonalityProfile::Select(std::string_view Id, std::string& Error)
{
    Error.clear();
    std::vector<PersonalityProfileEntry> Profiles = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    bool Found = false;
    for (PersonalityProfileEntry& Profile : Profiles)
    {
        Profile.Active = Profile.Id == Id;
        Found = Found || Profile.Active;
    }
    if (!Found)
    {
        Error = "Personality profile not found.";
        return false;
    }
    return RewriteProfiles(Directory, Profiles, Error);
}

}

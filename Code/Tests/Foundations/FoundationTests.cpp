#include <PCH/PCH.h>

#include <Memory/Memory.h>
#include <Agent/Agent.h>
#include <Chats/Chats.h>
#include <Personality/Personality.h>
#include <Permissions/Permissions.h>
#include <Skills/Skills.h>
#include <Tools/Tools.h>
#include <Projects/Projects.h>

#include "Tests/Support/Check.h"

namespace
{

std::filesystem::path MakeTempDirectory(std::string_view Name)
{
    const auto Unique = std::chrono::steady_clock::now().time_since_epoch().count();
    auto Path = std::filesystem::temp_directory_path() /
                (std::string(Name) + "-" + std::to_string(Unique));
    std::filesystem::create_directories(Path);
    return Path;
}

}

int main()
{
    using Wryden::Testing::Check;

    const auto Temp = MakeTempDirectory("WrydenFoundationTests");
    const auto MemoryDirectory = Temp / "Memory";
    Wryden::MemoryStore Memories(MemoryDirectory);
    std::string Error;
    Check(Memories.Add("prefers concise answers", Error) && Error.empty(),
          "memory can be persisted");
    const auto MemoriesFound = Memories.Retrieve("concise", 5, Error);
    Check(Error.empty() && MemoriesFound.size() == 1 &&
          MemoriesFound[0].Text == "prefers concise answers",
          "memory retrieval finds relevant entries");

    Wryden::PersonalityProfile Personality(Temp / "Config");
    Check(Personality.Save("Be direct and practical.", Error) && Error.empty(),
          "personality configuration can be saved");
    std::string Instructions;
    Check(Personality.Load(Instructions, Error) && Error.empty() &&
          Instructions == "Be direct and practical.",
          "personality configuration can be loaded");

    Wryden::PermissionPolicy Permissions(Temp / "Config/permissions.json");
    Check(Permissions.Load(Error) && Error.empty(),
          "permissions configuration loads safely");
    Check(Permissions.Decide("shell") == Wryden::PermissionDecision::Ask,
          "unknown operations require approval");
    Check(Permissions.Set("shell", Wryden::PermissionDecision::Allow, Error),
          "permission decisions can be persisted");
    Check(Permissions.Decide("shell") == Wryden::PermissionDecision::Allow,
          "persisted allow decisions are applied");

    Wryden::ToolRegistry Tools(Permissions);
    Check(Tools.Register({"echo", "Return input"}, [](std::string_view Input)
                         {
                             return Wryden::ToolResult{true, std::string(Input), {}};
                         }, Error),
          "tools can be registered");
    Check(Permissions.Set("echo", Wryden::PermissionDecision::Allow, Error),
          "tool permissions can be allowed");
    const auto Allowed = Tools.Execute("echo", "hello", Error);
    Check(Allowed.Succeeded && Allowed.Output == "hello" && Error.empty(),
          "allowed tools execute and return results");
    Check(Permissions.Set("echo", Wryden::PermissionDecision::Deny, Error),
          "tool permissions can be denied");
    const auto Denied = Tools.Execute("echo", "hello", Error);
    Check(!Denied.Succeeded && !Error.empty(),
          "denied tools cannot execute");

    const auto SkillsDirectory = Temp / "Skills";
    std::filesystem::create_directories(SkillsDirectory / "review");
    std::ofstream(SkillsDirectory / "review/skill.json")
        << R"({"name":"review","description":"Review changes"})";
    std::ofstream(SkillsDirectory / "review/instructions.md")
        << "Check correctness and architecture.";
    Wryden::SkillLoader Skills(SkillsDirectory);
    const auto Available = Skills.Discover(Error);
    Check(Error.empty() && Available.size() == 1 && Available[0].Name == "review",
          "skills are discovered from installed skill metadata");
    std::string SkillInstructions;
    Check(Skills.Load("review", SkillInstructions, Error) &&
          SkillInstructions == "Check correctness and architecture.",
          "skill instructions can be loaded");

    Wryden::MemoryEntry UpdatedMemory;
    UpdatedMemory.Text = "prefers short answers";
    UpdatedMemory.Category = "Preferences";
    Check(Memories.Update("missing", UpdatedMemory, Error) == false,
          "invalid memory updates are rejected");
    const auto ListedMemories = Memories.List(Error);
    Check(Error.empty() && ListedMemories.size() == 1,
          "memory list exposes persisted entries");
    Check(Memories.Update(ListedMemories[0].Id, UpdatedMemory, Error),
          "memory entries can be updated");
    Check(Memories.Delete(ListedMemories[0].Id, Error),
          "memory entries can be deleted");

    Wryden::PersonalityProfileEntry Custom;
    Custom.Id = "direct";
    Custom.Name = "Direct";
    Custom.Instructions = "Be direct.";
    Custom.Active = true;
    Check(Personality.Create(Custom, Error) && Error.empty(),
          "named personality profiles can be created");
    Check(Personality.Select("direct", Error) && Error.empty(),
          "active personality profiles can be selected");
    Check(Personality.Delete("direct", Error) && Error.empty(),
          "personality profiles can be deleted");

    bool ApprovalAccepted = false;
    Check(Permissions.Set("shell", Wryden::PermissionDecision::Ask, Error),
          "permission Ask decisions can be persisted");
    Permissions.SetApprovalHandler([&ApprovalAccepted](std::string_view,
                                                        std::string_view)
                                   {
                                       ApprovalAccepted = true;
                                       return Wryden::PermissionDecision::Allow;
                                   });
    Check(Permissions.RequestApproval("shell", "run command") ==
          Wryden::PermissionDecision::Allow && ApprovalAccepted,
          "permission Ask decisions can be approved through the application contract");

    Check(!Skills.IsValidName("../escape"),
          "skill names reject directory traversal");

    Wryden::ProjectStore Projects(Temp / "Projects");
    Wryden::ProjectEntry Project;
    Project.Id = "project-one";
    Project.Name = "Wryden";
    Check(Projects.Create(Project, Error) && Error.empty(),
          "projects can be created");
    Check(Projects.List(Error).size() == 1,
          "projects can be listed");

    const auto ApplicationConfig = Temp / "ApplicationConfig";
    const auto ApplicationData = Temp / "ApplicationData";
    const auto ApplicationCache = Temp / "ApplicationCache";
    Wryden::ChatStorage ExistingChats(ApplicationData / "Chats");
    Check(ExistingChats.Append("sample-chat",
                               {Wryden::MessageRole::User, "Saved conversation"},
                               Error),
          "chat fixture can be stored");
    Check(ExistingChats.Append("sample-chat",
                               {Wryden::MessageRole::Assistant, "Saved reply"},
                               Error),
          "chat reply fixture can be stored");
    {
        Wryden::WrydenApplication Application(
            Wryden::DataDirectory(ApplicationConfig, ApplicationData, ApplicationCache),
            "http://127.0.0.1:8080");
        Check(Application.Initialize(Error) && Error.empty(),
              "application boundary initializes for chat selection");
        const auto ChatList = Application.ListChats(Error);
        Check(Error.empty() && ChatList.size() == 1 &&
              ChatList[0].Id == "sample-chat",
              "application boundary lists persisted conversations");
        Check(Application.OpenChat("sample-chat", Error) && Error.empty(),
              "application boundary opens a persisted conversation");
        Check(Application.GetActiveChatId() == "sample-chat" &&
              Application.GetHistory().size() == 2,
              "active conversation and messages update after selection");
    }

    std::filesystem::remove_all(Temp);
    return Wryden::Testing::Finish();
}

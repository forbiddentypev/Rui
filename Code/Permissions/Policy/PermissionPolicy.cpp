#include <PCH/PCH.h>

#include "Permissions/Policy/PermissionPolicy.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

PermissionPolicy::PermissionPolicy(std::filesystem::path File) : File(std::move(File)) {}

PermissionDecision PermissionPolicy::Decide(std::string_view Operation) const
{
    const auto Found = Decisions.find(std::string(Operation));
    return Found == Decisions.end() ? PermissionDecision::Ask : Found->second;
}

void PermissionPolicy::SetApprovalHandler(PermissionApprovalHandler Handler)
{
    ApprovalHandler = std::move(Handler);
}

PermissionDecision PermissionPolicy::RequestApproval(std::string_view Operation,
                                                      std::string_view Explanation) const
{
    const PermissionDecision Configured = Decide(Operation);
    if (Configured != PermissionDecision::Ask)
    {
        return Configured;
    }
    if (!ApprovalHandler)
    {
        return PermissionDecision::Deny;
    }
    return ApprovalHandler(Operation, Explanation);
}

bool PermissionPolicy::Set(std::string_view Operation, PermissionDecision Decision, std::string& Error)
{
    if (Operation.empty())
    {
        Error = "Permission operation cannot be empty.";
        return false;
    }
    Decisions[std::string(Operation)] = Decision;
    return Save(Error);
}

bool PermissionPolicy::Load(std::string& Error)
{
    Decisions.clear();
    std::ifstream Input(File);
    if (!Input)
    {
        if (!std::filesystem::exists(File))
        {
            return true;
        }
        Error = "Could not open permissions configuration.";
        return false;
    }
    const auto Json = nlohmann::json::parse(Input, nullptr, false);
    if (!Json.is_object())
    {
        Error = "Permissions configuration is invalid.";
        return false;
    }
    for (auto& Item : Json.items())
    {
        if (!Item.value().is_string())
        {
            continue;
        }
        const std::string Decision = Item.value().get<std::string>();
        Decisions[Item.key()] = Decision == "allow" ? PermissionDecision::Allow
                              : Decision == "deny" ? PermissionDecision::Deny
                                                   : PermissionDecision::Ask;
    }
    return true;
}

bool PermissionPolicy::Save(std::string& Error) const
{
    std::error_code FileError;
    std::filesystem::create_directories(File.parent_path(), FileError);
    if (FileError)
    {
        Error = FileError.message();
        return false;
    }
    nlohmann::json Json = nlohmann::json::object();
    for (const auto& Item : Decisions)
    {
        Json[Item.first] = Item.second == PermissionDecision::Allow ? "allow"
                         : Item.second == PermissionDecision::Deny ? "deny" : "ask";
    }
    std::ofstream Output(File);
    if (!Output)
    {
        Error = "Could not write permissions configuration.";
        return false;
    }
    Output << Json.dump(2) << '\n';
    return static_cast<bool>(Output);
}

}

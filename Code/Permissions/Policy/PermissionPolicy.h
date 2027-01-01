#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

enum class PermissionDecision
{
    Allow,
    Deny,
    Ask
};

using PermissionApprovalHandler =
    std::function<PermissionDecision(std::string_view Operation, std::string_view Explanation)>;

class PermissionPolicy
{
public:
    explicit PermissionPolicy(std::filesystem::path File);
    PermissionDecision Decide(std::string_view Operation) const;
    bool Set(std::string_view Operation, PermissionDecision Decision, std::string& Error);
    bool Load(std::string& Error);
    bool Save(std::string& Error) const;
    void SetApprovalHandler(PermissionApprovalHandler Handler);
    PermissionDecision RequestApproval(std::string_view Operation,
                                       std::string_view Explanation) const;

private:
    std::filesystem::path File;
    std::map<std::string, PermissionDecision> Decisions;
    mutable PermissionApprovalHandler ApprovalHandler;
};

}

#pragma once

#include <PCH/PCH.h>

#include <Permissions/Permissions.h>

namespace Wryden
{

struct ToolResult
{
    bool Succeeded = false;
    std::string Output;
    std::string Error;
};

struct ToolDefinition
{
    std::string Name;
    std::string Description;
};

using ToolHandler = std::function<ToolResult(std::string_view)>;

class ToolRegistry
{
public:
    explicit ToolRegistry(PermissionPolicy& Permissions);
    bool Register(ToolDefinition Definition, ToolHandler Handler, std::string& Error);
    ToolResult Execute(std::string_view Name, std::string_view Input, std::string& Error) const;
    std::vector<ToolDefinition> List() const;

private:
    PermissionPolicy& Permissions;
    std::map<std::string, ToolHandler> Handlers;
    std::map<std::string, ToolDefinition> Definitions;
};

}

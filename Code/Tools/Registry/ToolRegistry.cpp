#include <PCH/PCH.h>

#include "Tools/Registry/ToolRegistry.h"

namespace Wryden
{

ToolRegistry::ToolRegistry(PermissionPolicy& Permissions) : Permissions(Permissions) {}

bool ToolRegistry::Register(ToolDefinition Definition, ToolHandler Handler, std::string& Error)
{
    if (Definition.Name.empty() || !Handler)
    {
        Error = "Tool name and handler are required.";
        return false;
    }
    if (Handlers.find(Definition.Name) != Handlers.end())
    {
        Error = "A tool named '" + Definition.Name + "' is already registered.";
        return false;
    }
    const std::string Name = Definition.Name;
    Definitions[Name] = std::move(Definition);
    Handlers[Name] = std::move(Handler);
    return true;
}

ToolResult ToolRegistry::Execute(std::string_view Name, std::string_view Input, std::string& Error) const
{
    Error.clear();
    const auto Handler = Handlers.find(std::string(Name));
    if (Handler == Handlers.end())
    {
        Error = "Unknown tool: " + std::string(Name);
        return {};
    }
    PermissionDecision Decision = Permissions.RequestApproval(
        Name, "Allow tool '" + std::string(Name) + "' to execute?");
    if (Decision != PermissionDecision::Allow)
    {
        Error = "Permission denied for tool: " + std::string(Name);
        return {};
    }
    try
    {
        return Handler->second(Input);
    }
    catch (const std::exception& Exception)
    {
        Error = "Tool execution failed: " + std::string(Exception.what());
        return {};
    }
}

std::vector<ToolDefinition> ToolRegistry::List() const
{
    std::vector<ToolDefinition> Result;
    for (const auto& Item : Definitions)
    {
        Result.push_back(Item.second);
    }
    return Result;
}

}

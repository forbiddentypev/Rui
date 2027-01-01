#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

struct MemoryEntry
{
    std::string Id;
    std::string Text;
    std::string Category = "General";
    std::string Source;
    int Importance = 0;
    std::vector<std::string> Tags;
    std::string CreatedAt;
    std::string UpdatedAt;
};

class MemoryStore
{
public:
    explicit MemoryStore(std::filesystem::path Directory);
    bool Add(std::string_view Text, std::string& Error);
    bool Add(const MemoryEntry& Entry, std::string& Error);
    bool Update(std::string_view Id, const MemoryEntry& Entry, std::string& Error);
    bool Delete(std::string_view Id, std::string& Error);
    std::vector<MemoryEntry> Retrieve(std::string_view Query, std::size_t Maximum, std::string& Error) const;
    std::vector<MemoryEntry> List(std::string& Error) const;

private:
    std::filesystem::path Directory;
};

}

#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

namespace Wryden
{

struct MemoryEntry
{
    std::string Text;
};

class MemoryStore
{
public:
    explicit MemoryStore(std::filesystem::path Directory);
    bool Add(std::string_view Text, std::string& Error);
    std::vector<MemoryEntry> Retrieve(std::string_view Query, std::size_t Maximum, std::string& Error) const;
    std::vector<MemoryEntry> List(std::string& Error) const;

private:
    std::filesystem::path Directory;
};

}

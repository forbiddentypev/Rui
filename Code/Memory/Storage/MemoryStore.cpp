#include <PCH/PCH.h>

#include "Memory/Storage/MemoryStore.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

namespace
{
std::filesystem::path File(std::filesystem::path Directory)
{
    return Directory / "Memories.jsonl";
}
}

MemoryStore::MemoryStore(std::filesystem::path Directory) : Directory(std::move(Directory)) {}

bool MemoryStore::Add(std::string_view Text, std::string& Error)
{
    if (Text.empty())
    {
        Error = "Memory text cannot be empty.";
        return false;
    }
    std::error_code FileError;
    std::filesystem::create_directories(Directory, FileError);
    if (FileError)
    {
        Error = FileError.message();
        return false;
    }
    std::ofstream Output(File(Directory), std::ios::app);
    if (!Output)
    {
        Error = "Could not open memory storage.";
        return false;
    }
    nlohmann::json Entry = {{"text", std::string(Text)}};
    Output << Entry.dump() << '\n';
    return static_cast<bool>(Output);
}

std::vector<MemoryEntry> MemoryStore::List(std::string& Error) const
{
    std::vector<MemoryEntry> Entries;
    std::ifstream Input(File(Directory));
    if (!Input)
    {
        if (!std::filesystem::exists(File(Directory)))
        {
            return Entries;
        }
        Error = "Could not open memory storage.";
        return Entries;
    }
    std::string Line;
    while (std::getline(Input, Line))
    {
        const auto Json = nlohmann::json::parse(Line, nullptr, false);
        if (Json.is_object() && Json.contains("text") && Json["text"].is_string())
        {
            Entries.push_back({Json["text"].get<std::string>()});
        }
    }
    return Entries;
}

std::vector<MemoryEntry> MemoryStore::Retrieve(std::string_view Query,
                                                std::size_t Maximum,
                                                std::string& Error) const
{
    std::vector<MemoryEntry> Result;
    if (Maximum == 0)
    {
        return Result;
    }
    std::string LowerQuery(Query);
    std::transform(LowerQuery.begin(), LowerQuery.end(), LowerQuery.begin(),
                   [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });
    for (const MemoryEntry& Entry : List(Error))
    {
        if (Error.empty())
        {
            std::string LowerText = Entry.Text;
            std::transform(LowerText.begin(), LowerText.end(), LowerText.begin(),
                           [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });
            if (LowerQuery.empty() || LowerText.find(LowerQuery) != std::string::npos)
            {
                Result.insert(Result.begin(), Entry);
                if (Result.size() > Maximum)
                {
                    Result.pop_back();
                }
            }
        }
    }
    return Result;
}

}

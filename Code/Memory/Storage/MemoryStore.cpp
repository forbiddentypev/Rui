#include <PCH/PCH.h>

#include "Memory/Storage/MemoryStore.h"

#include <nlohmann/json.hpp>

namespace Wryden
{

namespace
{

std::filesystem::path MemoryFile(const std::filesystem::path& Directory)
{
    return Directory / "Memories.jsonl";
}

std::string Lower(std::string Text)
{
    std::transform(Text.begin(), Text.end(), Text.begin(),
                   [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });
    return Text;
}

std::string Timestamp()
{
    const auto Now = std::chrono::system_clock::now();
    const auto Seconds = std::chrono::duration_cast<std::chrono::seconds>(Now.time_since_epoch()).count();
    return std::to_string(Seconds);
}

std::string MakeId()
{
    return "mem-" + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
}

nlohmann::json ToJson(const MemoryEntry& Entry)
{
    nlohmann::json Json = {
        {"id", Entry.Id},
        {"text", Entry.Text},
        {"category", Entry.Category},
        {"source", Entry.Source},
        {"importance", Entry.Importance},
        {"tags", Entry.Tags},
        {"created", Entry.CreatedAt},
        {"updated", Entry.UpdatedAt}
    };
    return Json;
}

bool FromJson(const nlohmann::json& Json, MemoryEntry& Entry)
{
    if (!Json.is_object() || !Json.contains("text") || !Json["text"].is_string())
    {
        return false;
    }
    Entry.Text = Json["text"].get<std::string>();
    if (Entry.Text.empty())
    {
        return false;
    }
    Entry.Id = Json.value("id", MakeId());
    if (Entry.Id.empty())
    {
        return false;
    }
    Entry.Category = Json.value("category", std::string("General"));
    Entry.Source = Json.value("source", std::string());
    Entry.Importance = Json.value("importance", 0);
    Entry.CreatedAt = Json.value("created", std::string());
    Entry.UpdatedAt = Json.value("updated", std::string());
    if (Json.contains("tags") && Json["tags"].is_array())
    {
        for (const auto& Tag : Json["tags"])
        {
            if (Tag.is_string())
            {
                Entry.Tags.push_back(Tag.get<std::string>());
            }
        }
    }
    return true;
}

bool Rewrite(const std::filesystem::path& Directory,
             const std::vector<MemoryEntry>& Entries,
             std::string& Error)
{
    std::error_code FileError;
    std::filesystem::create_directories(Directory, FileError);
    if (FileError)
    {
        Error = FileError.message();
        return false;
    }
    const std::filesystem::path Temporary = MemoryFile(Directory).string() + ".tmp";
    std::ofstream Output(Temporary, std::ios::trunc);
    if (!Output)
    {
        Error = "Could not write memory storage.";
        return false;
    }
    for (const MemoryEntry& Entry : Entries)
    {
        Output << ToJson(Entry).dump() << '\n';
    }
    Output.close();
    if (!Output)
    {
        Error = "Could not complete memory storage update.";
        return false;
    }
    std::error_code RenameError;
    std::filesystem::rename(Temporary, MemoryFile(Directory), RenameError);
    if (RenameError)
    {
        std::filesystem::remove(MemoryFile(Directory), RenameError);
        std::filesystem::rename(Temporary, MemoryFile(Directory), RenameError);
    }
    if (RenameError)
    {
        Error = "Could not replace memory storage: " + RenameError.message();
        return false;
    }
    return true;
}

}

MemoryStore::MemoryStore(std::filesystem::path StorageDirectory)
    : Directory(std::move(StorageDirectory)) {}

bool MemoryStore::Add(std::string_view Text, std::string& Error)
{
    Error.clear();
    MemoryEntry Entry;
    Entry.Text = std::string(Text);
    Entry.Source = "Conversation";
    return Add(Entry, Error);
}

bool MemoryStore::Add(const MemoryEntry& Entry, std::string& Error)
{
    Error.clear();
    if (Entry.Text.empty())
    {
        Error = "Memory text cannot be empty.";
        return false;
    }
    std::vector<MemoryEntry> Entries = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    MemoryEntry Stored = Entry;
    Stored.Id = Entry.Id.empty() ? MakeId() : Entry.Id;
    if (Stored.CreatedAt.empty())
    {
        Stored.CreatedAt = Timestamp();
    }
    Stored.UpdatedAt = Stored.CreatedAt;
    for (const MemoryEntry& Existing : Entries)
    {
        if (Existing.Id == Stored.Id)
        {
            Error = "A memory with this identifier already exists.";
            return false;
        }
    }
    Entries.push_back(std::move(Stored));
    return Rewrite(Directory, Entries, Error);
}

bool MemoryStore::Update(std::string_view Id, const MemoryEntry& Entry, std::string& Error)
{
    Error.clear();
    if (Id.empty() || Entry.Text.empty())
    {
        Error = "Memory identifier and text are required.";
        return false;
    }
    std::vector<MemoryEntry> Entries = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    for (MemoryEntry& Existing : Entries)
    {
        if (Existing.Id == Id)
        {
            MemoryEntry Updated = Entry;
            Updated.Id = Existing.Id;
            Updated.CreatedAt = Existing.CreatedAt;
            Updated.UpdatedAt = Timestamp();
            Existing = std::move(Updated);
            return Rewrite(Directory, Entries, Error);
        }
    }
    Error = "Memory not found.";
    return false;
}

bool MemoryStore::Delete(std::string_view Id, std::string& Error)
{
    Error.clear();
    if (Id.empty())
    {
        Error = "Memory identifier is required.";
        return false;
    }
    std::vector<MemoryEntry> Entries = List(Error);
    if (!Error.empty())
    {
        return false;
    }
    const auto OriginalSize = Entries.size();
    Entries.erase(std::remove_if(Entries.begin(), Entries.end(),
                                 [Id](const MemoryEntry& Entry) { return Entry.Id == Id; }),
                  Entries.end());
    if (Entries.size() == OriginalSize)
    {
        Error = "Memory not found.";
        return false;
    }
    return Rewrite(Directory, Entries, Error);
}

std::vector<MemoryEntry> MemoryStore::List(std::string& Error) const
{
    Error.clear();
    std::vector<MemoryEntry> Entries;
    std::ifstream Input(MemoryFile(Directory));
    if (!Input)
    {
        if (!std::filesystem::exists(MemoryFile(Directory)))
        {
            return Entries;
        }
        Error = "Could not open memory storage.";
        return Entries;
    }
    std::string Line;
    while (std::getline(Input, Line))
    {
        if (Line.empty())
        {
            continue;
        }
        const nlohmann::json Json = nlohmann::json::parse(Line, nullptr, false);
        MemoryEntry Entry;
        if (FromJson(Json, Entry))
        {
            Entries.push_back(std::move(Entry));
        }
    }
    return Entries;
}

std::vector<MemoryEntry> MemoryStore::Retrieve(std::string_view Query,
                                                std::size_t Maximum,
                                                std::string& Error) const
{
    Error.clear();
    std::vector<MemoryEntry> Result;
    if (Maximum == 0)
    {
        return Result;
    }
    std::vector<std::string> Terms;
    std::string QueryText = Lower(std::string(Query));
    std::size_t Position = 0;
    while (Position < QueryText.size())
    {
        while (Position < QueryText.size() && std::isspace(static_cast<unsigned char>(QueryText[Position])))
        {
            ++Position;
        }
        const auto End = QueryText.find_first_of(" \t\r\n", Position);
        if (End == std::string::npos)
        {
            if (Position < QueryText.size())
            {
                Terms.push_back(QueryText.substr(Position));
            }
            break;
        }
        if (End > Position)
        {
            Terms.push_back(QueryText.substr(Position, End - Position));
        }
        Position = End;
    }

    std::vector<std::pair<int, MemoryEntry>> Ranked;
    for (const MemoryEntry& Entry : List(Error))
    {
        if (!Error.empty())
        {
            break;
        }
        const std::string Text = Lower(Entry.Text);
        int Score = Entry.Importance;
        for (const std::string& Term : Terms)
        {
            if (!Term.empty() && Text.find(Term) != std::string::npos)
            {
                Score += 10;
            }
        }
        if (Terms.empty() || Score > Entry.Importance)
        {
            Ranked.push_back({Score, Entry});
        }
    }
    std::sort(Ranked.begin(), Ranked.end(),
              [](const auto& Left, const auto& Right)
              {
                  return Left.first > Right.first;
              });
    for (const auto& [Score, Entry] : Ranked)
    {
        if (Result.size() >= Maximum)
        {
            break;
        }
        Result.push_back(Entry);
    }
    return Result;
}

}

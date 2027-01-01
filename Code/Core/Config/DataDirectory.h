#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

struct DataDirectoryResult
{
    bool Succeeded = false;
    std::filesystem::path Path;
    std::filesystem::path ConfigPath;
    std::filesystem::path DataPath;
    std::filesystem::path CachePath;
    std::string Error;
};

DataDirectoryResult GetDataDirectory();

enum class DataPlatform
{
    Auto,
    LinuxFlatpak,
    Android
};

class DataDirectory
{
public:
    static DataDirectoryResult Resolve(DataPlatform Platform = DataPlatform::Auto);

    explicit DataDirectory(std::filesystem::path Root);
    DataDirectory(std::filesystem::path ConfigRoot,
                  std::filesystem::path DataRoot,
                  std::filesystem::path CacheRoot);

    const std::filesystem::path& Config() const;
    const std::filesystem::path& Data() const;
    const std::filesystem::path& Cache() const;
    std::filesystem::path Chats() const;
    std::filesystem::path Memory() const;
    std::filesystem::path Models() const;
    std::filesystem::path Skills() const;
    std::filesystem::path Tools() const;
    bool CreateDirectories(std::string& Error) const;

private:
    std::filesystem::path ConfigPath;
    std::filesystem::path DataPath;
    std::filesystem::path CachePath;
};

}

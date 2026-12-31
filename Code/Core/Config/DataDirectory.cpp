#include <PCH/PCH.h>

#include "Core/Config/DataDirectory.h"

namespace Wryden
{

namespace
{

bool HasValue(const char* Value)
{
    return Value != nullptr && *Value != '\0';
}

}

DataDirectoryResult GetDataDirectory()
{
    return DataDirectory::Resolve();
}

DataDirectoryResult DataDirectory::Resolve(DataPlatform Platform)
{
    DataDirectoryResult Result;
    const char* WrydenHome = std::getenv("WRYDEN_HOME");
    if (Platform == DataPlatform::Auto && HasValue(WrydenHome))
    {
        Result.Succeeded = true;
        Result.Path = std::filesystem::path(WrydenHome);
        return Result;
    }

    if (Platform == DataPlatform::Android)
    {
        const char* Files = std::getenv("WRYDEN_ANDROID_FILES");
        const char* Config = std::getenv("WRYDEN_ANDROID_CONFIG");
        const char* Cache = std::getenv("WRYDEN_ANDROID_CACHE");
        if (HasValue(Files) && HasValue(Config) && HasValue(Cache))
        {
            Result.Succeeded = true;
            Result.Path = std::filesystem::path(Files);
            return Result;
        }
        Result.Error = "Android private storage paths are unavailable.";
        return Result;
    }

    if (Platform == DataPlatform::LinuxFlatpak)
    {
        const char* ConfigHome = std::getenv("XDG_CONFIG_HOME");
        const char* DataHome = std::getenv("XDG_DATA_HOME");
        const char* CacheHome = std::getenv("XDG_CACHE_HOME");
        const char* Home = std::getenv("HOME");
        std::filesystem::path DataPath;
        if (HasValue(DataHome))
        {
            DataPath = std::filesystem::path(DataHome);
            if (std::filesystem::path(DataHome).filename() != "wryden")
            {
                DataPath /= "wryden";
            }
        }
        else if (HasValue(Home))
        {
            DataPath = std::filesystem::path(Home) / ".var/app/com.artnae.wryden/data/wryden";
        }
        if (!DataPath.empty())
        {
            Result.Succeeded = true;
            Result.Path = std::move(DataPath);
            return Result;
        }
        Result.Error = "Could not determine Flatpak data storage.";
        return Result;
    }

    const char* Home = std::getenv("HOME");
    if (HasValue(Home))
    {
        Result.Succeeded = true;
        Result.Path = std::filesystem::path(Home) / ".wryden";
        return Result;
    }

    Result.Error = "Could not determine the Wryden data directory. Set WRYDEN_HOME or HOME.";
    return Result;
}

DataDirectory::DataDirectory(std::filesystem::path Root)
    : ConfigPath(Root / "config/wryden"),
      DataPath(Root / "data/wryden"),
      CachePath(Root / "cache/wryden")
{
}

DataDirectory::DataDirectory(std::filesystem::path ConfigRoot,
                             std::filesystem::path DataRoot,
                             std::filesystem::path CacheRoot)
    : ConfigPath(std::move(ConfigRoot)),
      DataPath(std::move(DataRoot)),
      CachePath(std::move(CacheRoot))
{
}

const std::filesystem::path& DataDirectory::Config() const { return ConfigPath; }
const std::filesystem::path& DataDirectory::Data() const { return DataPath; }
const std::filesystem::path& DataDirectory::Cache() const { return CachePath; }
std::filesystem::path DataDirectory::Chats() const { return DataPath / "Chats"; }
std::filesystem::path DataDirectory::Memory() const { return DataPath / "Memory"; }
std::filesystem::path DataDirectory::Models() const { return DataPath / "Models"; }
std::filesystem::path DataDirectory::Skills() const { return DataPath / "Skills"; }
std::filesystem::path DataDirectory::Tools() const { return DataPath / "Tools"; }

bool DataDirectory::CreateDirectories(std::string& Error) const
{
    std::error_code FileError;
    for (const auto& Directory : {ConfigPath, DataPath, CachePath, Chats(), Memory(),
                                  Models(), Skills(), Tools(), CachePath / "Temporary",
                                  CachePath / "Indexes"})
    {
        std::filesystem::create_directories(Directory, FileError);
        if (FileError)
        {
            Error = "Could not create Wryden storage directory '" + Directory.string() +
                    "': " + FileError.message();
            return false;
        }
    }
    return true;
}

}

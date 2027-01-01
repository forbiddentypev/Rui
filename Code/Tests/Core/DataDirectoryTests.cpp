#include <PCH/PCH.h>

#include <Core/Core.h>

#include "Tests/Support/Check.h"

namespace
{

std::string OriginalValue(const char* Name)
{
    const char* Value = std::getenv(Name);
    return Value != nullptr ? std::string(Value) : "";
}

}

int main()
{
    using Wryden::Testing::Check;

    const std::string OldHome = OriginalValue("HOME");
    const std::string OldWrydenHome = OriginalValue("WRYDEN_HOME");
    const std::string OldAndroidFiles = OriginalValue("WRYDEN_ANDROID_FILES");
    const std::string OldAndroidConfig = OriginalValue("WRYDEN_ANDROID_CONFIG");
    const std::string OldAndroidCache = OriginalValue("WRYDEN_ANDROID_CACHE");

    setenv("WRYDEN_HOME", "/tmp/wryden-home-test", 1);
    const auto FromWrydenHome = Wryden::GetDataDirectory();
    Check(FromWrydenHome.Succeeded && FromWrydenHome.Path == "/tmp/wryden-home-test",
          "WRYDEN_HOME is used when set");

    unsetenv("WRYDEN_HOME");
    setenv("HOME", "/tmp/home-test", 1);
    const auto FromHome = Wryden::GetDataDirectory();
    Check(FromHome.Succeeded && FromHome.Path == "/tmp/home-test/.wryden",
          "an unset WRYDEN_HOME falls back to HOME");

    unsetenv("WRYDEN_HOME");
    unsetenv("HOME");
    const auto Missing = Wryden::GetDataDirectory();
    Check(!Missing.Succeeded && !Missing.Error.empty(), "missing paths report an error");

    const Wryden::DataDirectory Separate("/tmp/wryden-config",
                                         "/tmp/wryden-data",
                                         "/tmp/wryden-cache");
    Check(Separate.Config() == "/tmp/wryden-config" &&
          Separate.Data() == "/tmp/wryden-data" &&
          Separate.Cache() == "/tmp/wryden-cache",
          "configuration, persistent data and cache are separated");
    Check(Separate.Chats() == "/tmp/wryden-data/Chats" &&
          Separate.Memory() == "/tmp/wryden-data/Memory" &&
          Separate.Models() == "/tmp/wryden-data/Models" &&
          Separate.Skills() == "/tmp/wryden-data/Skills" &&
          Separate.Tools() == "/tmp/wryden-data/Tools",
          "persistent storage category paths are resolved centrally");

    setenv("WRYDEN_ANDROID_FILES", "/data/user/0/com.artnae.wryden/files", 1);
    setenv("WRYDEN_ANDROID_CONFIG", "/data/user/0/com.artnae.wryden/files/config", 1);
    setenv("WRYDEN_ANDROID_CACHE", "/data/user/0/com.artnae.wryden/cache", 1);
    const auto FromAndroid = Wryden::DataDirectory::Resolve(Wryden::DataPlatform::Android);
    Check(FromAndroid.Succeeded &&
          FromAndroid.ConfigPath == "/data/user/0/com.artnae.wryden/files/config" &&
          FromAndroid.DataPath == "/data/user/0/com.artnae.wryden/files" &&
          FromAndroid.CachePath == "/data/user/0/com.artnae.wryden/cache",
          "Android private storage roots are resolved separately");

    if (!OldHome.empty())
    {
        setenv("HOME", OldHome.c_str(), 1);
    }
    else
    {
        unsetenv("HOME");
    }
    if (!OldWrydenHome.empty())
    {
        setenv("WRYDEN_HOME", OldWrydenHome.c_str(), 1);
    }
    else
    {
        unsetenv("WRYDEN_HOME");
    }
    if (!OldAndroidFiles.empty())
    {
        setenv("WRYDEN_ANDROID_FILES", OldAndroidFiles.c_str(), 1);
    }
    else
    {
        unsetenv("WRYDEN_ANDROID_FILES");
    }
    if (!OldAndroidConfig.empty())
    {
        setenv("WRYDEN_ANDROID_CONFIG", OldAndroidConfig.c_str(), 1);
    }
    else
    {
        unsetenv("WRYDEN_ANDROID_CONFIG");
    }
    if (!OldAndroidCache.empty())
    {
        setenv("WRYDEN_ANDROID_CACHE", OldAndroidCache.c_str(), 1);
    }
    else
    {
        unsetenv("WRYDEN_ANDROID_CACHE");
    }
    return Wryden::Testing::Finish();
}

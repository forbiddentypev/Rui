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
    return Wryden::Testing::Finish();
}

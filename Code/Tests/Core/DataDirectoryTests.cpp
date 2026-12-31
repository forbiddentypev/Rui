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
    using Rui::Testing::Check;

    const std::string OldHome = OriginalValue("HOME");
    const std::string OldWrydenHome = OriginalValue("WRYDEN_HOME");
    const std::string OldRuiHome = OriginalValue("RUI_HOME");

    unsetenv("RUI_HOME");
    setenv("WRYDEN_HOME", "/tmp/wryden-home-test", 1);
    const auto FromWrydenHome = Rui::GetDataDirectory();
    Check(FromWrydenHome.Succeeded && FromWrydenHome.Path == "/tmp/wryden-home-test",
          "WRYDEN_HOME is used when set");

    unsetenv("WRYDEN_HOME");
    setenv("RUI_HOME", "/tmp/rui-home-test", 1);
    const auto FromRuiHome = Rui::GetDataDirectory();
    Check(FromRuiHome.Succeeded && FromRuiHome.Path == "/tmp/rui-home-test",
          "RUI_HOME is used when set");

    setenv("RUI_HOME", "", 1);
    setenv("HOME", "/tmp/home-test", 1);
    const auto FromHome = Rui::GetDataDirectory();
    Check(FromHome.Succeeded && FromHome.Path == "/tmp/home-test/.wryden",
          "an empty WRYDEN_HOME and RUI_HOME fall back to HOME");

    unsetenv("RUI_HOME");
    unsetenv("WRYDEN_HOME");
    unsetenv("HOME");
    const auto Missing = Rui::GetDataDirectory();
    Check(!Missing.Succeeded && !Missing.Error.empty(), "missing paths report an error");

    if (!OldHome.empty())
    {
        setenv("HOME", OldHome.c_str(), 1);
    }
    else
    {
        unsetenv("HOME");
    }
    if (!OldRuiHome.empty())
    {
        setenv("RUI_HOME", OldRuiHome.c_str(), 1);
    }
    else
    {
        unsetenv("RUI_HOME");
    }
    if (!OldWrydenHome.empty())
    {
        setenv("WRYDEN_HOME", OldWrydenHome.c_str(), 1);
    }
    else
    {
        unsetenv("WRYDEN_HOME");
    }
    return Rui::Testing::Finish();
}

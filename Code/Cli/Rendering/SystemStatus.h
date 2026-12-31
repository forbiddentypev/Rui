#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

// Values are "n/a" when the system does not allow reading them.
struct SystemStatus
{
    std::string Cpu = "n/a";
    std::string Ram = "n/a";
    std::string Disk = "n/a";
    std::string Load = "n/a";
};

class SystemProbe
{
public:
    SystemProbe();

    // CPU use is measured since the previous call.
    SystemStatus Read(const std::filesystem::path& DiskPath);

private:
    std::uint64_t BusyTicks = 0;
    std::uint64_t TotalTicks = 0;
};

std::string GetPlatformName();
std::string FormatUptime(std::chrono::seconds Elapsed);

}

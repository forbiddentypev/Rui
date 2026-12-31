#include <PCH/PCH.h>

#include "Cli/Rendering/SystemStatus.h"

#include <sys/statvfs.h>
#include <sys/sysinfo.h>

namespace Wryden
{

namespace
{

struct CpuTicks
{
    std::uint64_t Busy = 0;
    std::uint64_t Total = 0;
};

std::optional<CpuTicks> ReadCpuTicks()
{
    std::ifstream File("/proc/stat");
    std::string Label;
    File >> Label;
    CpuTicks Ticks;
    // user, nice, system, idle, iowait, irq, softirq, steal
    for (int Field = 0; Field < 8; ++Field)
    {
        std::uint64_t Value = 0;
        if (!(File >> Value))
        {
            return std::nullopt;
        }
        Ticks.Total += Value;
        if (Field != 3 && Field != 4)
        {
            Ticks.Busy += Value;
        }
    }
    return Ticks;
}

std::string OneDecimal(std::uint64_t Numerator, std::uint64_t Denominator)
{
    const std::uint64_t Tenths = (Numerator * 10 + Denominator / 2) / Denominator;
    return std::to_string(Tenths / 10) + "." + std::to_string(Tenths % 10);
}

}

SystemProbe::SystemProbe()
{
    if (const auto Ticks = ReadCpuTicks())
    {
        BusyTicks = Ticks->Busy;
        TotalTicks = Ticks->Total;
    }
}

SystemStatus SystemProbe::Read(const std::filesystem::path& DiskPath)
{
    SystemStatus Status;

    if (const auto Ticks = ReadCpuTicks(); Ticks && Ticks->Total > TotalTicks && Ticks->Busy >= BusyTicks)
    {
        Status.Cpu = std::to_string((Ticks->Busy - BusyTicks) * 100 / (Ticks->Total - TotalTicks)) + "%";
        BusyTicks = Ticks->Busy;
        TotalTicks = Ticks->Total;
    }

    std::ifstream Memory("/proc/meminfo");
    std::string Key;
    std::uint64_t Value = 0;
    std::uint64_t Total = 0;
    std::uint64_t Available = 0;
    std::string Unit;
    while (Memory >> Key >> Value && std::getline(Memory, Unit))
    {
        if (Key == "MemTotal:")
        {
            Total = Value;
        }
        else if (Key == "MemAvailable:")
        {
            Available = Value;
        }
    }
    constexpr std::uint64_t KibibytesPerGibibyte = 1024 * 1024;
    if (Total > 0 && Available > 0 && Available <= Total)
    {
        Status.Ram = OneDecimal(Total - Available, KibibytesPerGibibyte) + " GB / " +
                     std::to_string((Total + KibibytesPerGibibyte / 2) / KibibytesPerGibibyte) + " GB";
    }

    struct statvfs Disk {};
    if (statvfs(DiskPath.c_str(), &Disk) == 0 && Disk.f_blocks > 0)
    {
        const auto Used = static_cast<std::uint64_t>(Disk.f_blocks - Disk.f_bfree);
        const auto Usable = Used + static_cast<std::uint64_t>(Disk.f_bavail);
        if (Usable > 0)
        {
            Status.Disk = std::to_string(Used * 100 / Usable) + "%";
        }
    }

    struct sysinfo System {};
    if (sysinfo(&System) == 0)
    {
        const std::uint64_t Hundredths = static_cast<std::uint64_t>(System.loads[0]) * 100 / 65536;
        const std::uint64_t Fraction = Hundredths % 100;
        Status.Load = std::to_string(Hundredths / 100) + (Fraction < 10 ? ".0" : ".") + std::to_string(Fraction);
    }
    return Status;
}

std::string GetPlatformName()
{
    if (std::getenv("TERMUX_VERSION") != nullptr)
    {
        return "Android (Termux)";
    }
    std::ifstream File("/etc/os-release");
    std::string Line;
    std::string Name;
    std::string Version;
    const auto Value = [&](std::size_t Start)
    {
        std::string Result = Line.substr(Start);
        std::erase(Result, '"');
        return Result;
    };
    while (std::getline(File, Line))
    {
        if (Line.starts_with("NAME="))
        {
            Name = Value(5);
        }
        else if (Line.starts_with("VERSION_ID="))
        {
            Version = Value(11);
        }
    }
    if (Name.empty())
    {
        return "Linux";
    }
    const std::string Distribution = Name.substr(0, Name.find(' '));
    return "Linux (" + Distribution + (Version.empty() ? "" : " " + Version) + ")";
}

std::string FormatUptime(std::chrono::seconds Elapsed)
{
    const auto Total = Elapsed.count();
    const auto Pair = [](long long Value)
    {
        return (Value < 10 ? "0" : "") + std::to_string(Value);
    };
    return Pair(Total / 3600) + ":" + Pair(Total / 60 % 60) + ":" + Pair(Total % 60);
}

}

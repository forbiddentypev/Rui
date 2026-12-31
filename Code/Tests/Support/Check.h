#pragma once

#include <PCH/PCH.h>

namespace Wryden::Testing
{

inline int FailureCount = 0;

inline void Check(bool Condition, std::string_view Name)
{
    if (!Condition)
    {
        std::cerr << "Failed: " << Name << '\n';
        ++FailureCount;
    }
}

inline int Finish()
{
    return FailureCount == 0 ? 0 : 1;
}

}

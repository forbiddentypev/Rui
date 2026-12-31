#pragma once

#include <PCH/PCH.h>

namespace Wryden
{

// While alive, Ctrl+C sets a flag instead of ending the program.
class InterruptScope
{
public:
    InterruptScope();
    ~InterruptScope();

    InterruptScope(const InterruptScope&) = delete;
    InterruptScope& operator=(const InterruptScope&) = delete;

    const std::atomic<bool>& GetFlag() const;

private:
    struct sigaction Previous {};
};

}

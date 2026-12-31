#include <PCH/PCH.h>

#include "Cli/Input/Interrupt.h"

namespace Wryden
{

namespace
{

std::atomic<bool> Interrupted = false;
static_assert(std::atomic<bool>::is_always_lock_free);

void HandleInterrupt(int)
{
    Interrupted = true;
}

}

InterruptScope::InterruptScope()
{
    Interrupted = false;
    struct sigaction Action {};
    Action.sa_handler = HandleInterrupt;
    sigemptyset(&Action.sa_mask);
    Action.sa_flags = SA_RESTART;
    sigaction(SIGINT, &Action, &Previous);
}

InterruptScope::~InterruptScope()
{
    sigaction(SIGINT, &Previous, nullptr);
}

const std::atomic<bool>& InterruptScope::GetFlag() const
{
    return Interrupted;
}

}

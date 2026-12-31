#include <PCH/PCH.h>

#include "Cli/Rendering/Motion.h"

#include <cstdlib>

namespace Rui
{

namespace
{

constexpr std::array<std::string_view, 5> UnicodeIdle{"\xE2\x97\x87",
                                                       "\xE2\x97\x86",
                                                       "\xE2\x97\x87",
                                                       "\xE2\x97\x86",
                                                       "\xE2\x97\x87"};
constexpr std::array<std::string_view, 6> UnicodeThinking{"\xE2\xA0\x8B",
                                                           "\xE2\xA0\x99",
                                                           "\xE2\xA0\xB9",
                                                           "\xE2\xA0\xB8",
                                                           "\xE2\xA0\xBC",
                                                           "\xE2\xA0\xB4"};
constexpr std::array<std::string_view, 6> UnicodeTool{"\xE2\x97\x88",
                                                       "\xE2\x97\x87",
                                                       "\xE2\xA7\x91",
                                                       "\xE2\x97\x87",
                                                       "\xE2\x97\x88",
                                                       "\xE2\xA7\x94"};
constexpr std::array<std::string_view, 5> Ascii{"-", "/", "|", "\\", "-"};

}

MotionController::MotionController(bool Reduced)
    : ReducedMotion(Reduced)
    , Unicode(DetectUnicodeTerminal())
{
}

void MotionController::SetState(MotionState Next)
{
    if (State != Next)
    {
        State = Next;
        FrameIndex = 0;
    }
}

void MotionController::SetUnicode(bool Enabled)
{
    Unicode = Enabled;
}

void MotionController::Advance()
{
    if (!ReducedMotion)
    {
        ++FrameIndex;
    }
}

MotionState MotionController::GetState() const
{
    return State;
}

std::string_view MotionController::GeometricFrame() const
{
    if (ReducedMotion)
    {
        return Unicode ? "\xE2\x97\x88" : "#";
    }
    if (!Unicode)
    {
        const std::size_t Index = FrameIndex % Ascii.size();
        return Ascii[Index];
    }
    if (State == MotionState::Thinking)
    {
        return UnicodeThinking[FrameIndex % UnicodeThinking.size()];
    }
    if (State == MotionState::Tool)
    {
        return UnicodeTool[FrameIndex % UnicodeTool.size()];
    }
    return UnicodeIdle[FrameIndex % UnicodeIdle.size()];
}

std::string_view MotionController::SpinnerFrame() const
{
    if (!Unicode)
    {
        return Ascii[FrameIndex % Ascii.size()];
    }
    return UnicodeThinking[FrameIndex % UnicodeThinking.size()];
}

std::string_view MotionController::ThinkingFrame() const
{
    if (ReducedMotion)
    {
        return "...";
    }
    if (!Unicode)
    {
        return Ascii[FrameIndex % Ascii.size()];
    }
    constexpr std::array<std::string_view, 4> Pulse{"\xE2\x97\x8F",
                                                     "\xE2\x97\x8E",
                                                     "\xE2\x97\x8C",
                                                     "\xE2\x97\x8E"};
    return Pulse[FrameIndex % Pulse.size()];
}

std::string MotionController::StepIndicator(MotionStepState Step) const
{
    switch (Step)
    {
    case MotionStepState::Pending:
        return Unicode ? "\xE2\x97\x8B" : "o";
    case MotionStepState::Active:
        return std::string(Unicode ? SpinnerFrame() : Ascii[FrameIndex % Ascii.size()]);
    case MotionStepState::Complete:
        return Unicode ? "\xE2\x9C\x93" : "[x]";
    case MotionStepState::Failed:
        return Unicode ? "\xE2\x9C\x95" : "[!]";
    }
    return Unicode ? "\xE2\x97\x8B" : "o";
}

std::string MotionController::RenderSteps(const std::vector<MotionStep>& Steps) const
{
    std::string Output;
    for (const MotionStep& Step : Steps)
    {
        if (!Output.empty())
        {
            Output += '\n';
        }
        Output += StepIndicator(Step.State) + " " + Step.Label;
    }
    return Output;
}

void MotionController::Reset()
{
    State = MotionState::Idle;
    FrameIndex = 0;
}

bool DetectUnicodeTerminal()
{
    const char* Language = std::getenv("LANG");
    if (Language == nullptr)
    {
        return false;
    }
    return std::string_view(Language).find("UTF-8") != std::string_view::npos ||
           std::string_view(Language).find("utf8") != std::string_view::npos;
}

bool DetectReducedMotion()
{
    return std::getenv("WRYDEN_REDUCED_MOTION") != nullptr ||
           std::getenv("NO_MOTION") != nullptr;
}

}

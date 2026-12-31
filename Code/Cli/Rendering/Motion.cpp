#include <PCH/PCH.h>

#include "Cli/Rendering/Motion.h"

#include "Cli/Input/LineEditor.h"
#include "Cli/Rendering/Canvas.h"
#include "Cli/Rendering/Renderer.h"

namespace Rui
{

namespace
{

constexpr std::array<std::string_view, 6> UnicodeGeometry{
    "\xE2\x97\x87", "\xE2\x97\x86", "\xE2\x97\x88", "\xE2\x97\x86", "\xE2\x97\x87", "\xE2\x97\x88"};
constexpr std::array<std::string_view, 6> UnicodeThinking{
    "\xE2\xA0\x8B", "\xE2\xA0\x99", "\xE2\xA0\xB9", "\xE2\xA0\xB8", "\xE2\xA0\xBC", "\xE2\xA0\xB4"};
constexpr std::array<std::string_view, 6> UnicodeTool{
    "\xE2\x97\x88", "\xE2\x97\x87", "\xE2\xA7\x91", "\xE2\x97\x87", "\xE2\x97\x88", "\xE2\xA7\x94"};
constexpr std::array<std::string_view, 4> UnicodePulse{
    "\xE2\x97\x8F", "\xE2\x97\x8E", "\xE2\x97\x8C", "\xE2\x97\x8E"};
constexpr std::array<std::string_view, 5> AsciiFrames{"-", "/", "|", "\\", "-"};
constexpr std::array<std::string_view, 4> AsciiGeometry{"o", "*", "+", "x"};

bool EnvironmentEnabled(const char* Name)
{
    const char* Value = std::getenv(Name);
    if (Value == nullptr || *Value == '\0')
    {
        return false;
    }
    return std::string_view(Value) != "0" && std::string_view(Value) != "false" &&
           std::string_view(Value) != "no";
}

int ActivityColumns()
{
    return std::max(std::min(TerminalColumns() - 1, 160), 10);
}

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

bool MotionController::IsReducedMotion() const
{
    return ReducedMotion;
}

std::string_view MotionController::GeometricFrame() const
{
    if (ReducedMotion)
    {
        return Unicode ? "\xE2\x97\x88" : "#";
    }
    if (State == MotionState::Tool)
    {
        return Unicode ? UnicodeTool[FrameIndex % UnicodeTool.size()]
                       : AsciiGeometry[FrameIndex % AsciiGeometry.size()];
    }
    if (State == MotionState::Thinking)
    {
        return Unicode ? UnicodeGeometry[FrameIndex % UnicodeGeometry.size()]
                       : AsciiGeometry[FrameIndex % AsciiGeometry.size()];
    }
    if (State == MotionState::Responding)
    {
        return Unicode ? "\xE2\x97\x86" : "#";
    }
    return Unicode ? UnicodeGeometry[FrameIndex % UnicodeGeometry.size()]
                   : AsciiGeometry[FrameIndex % AsciiGeometry.size()];
}

std::string_view MotionController::SpinnerFrame() const
{
    if (!Unicode)
    {
        return AsciiFrames[FrameIndex % AsciiFrames.size()];
    }
    return UnicodeThinking[FrameIndex % UnicodeThinking.size()];
}

std::string_view MotionController::ThinkingFrame() const
{
    if (ReducedMotion)
    {
        return Unicode ? "\xE2\x80\xA2" : ".";
    }
    if (!Unicode)
    {
        return AsciiFrames[FrameIndex % AsciiFrames.size()];
    }
    return UnicodePulse[FrameIndex % UnicodePulse.size()];
}

std::string MotionController::StepIndicator(MotionStepState Step) const
{
    switch (Step)
    {
    case MotionStepState::Pending:
        return Unicode ? "\xE2\x97\x8B" : "o";
    case MotionStepState::Active:
        return std::string(SpinnerFrame());
    case MotionStepState::Complete:
        return Unicode ? "\xE2\x9C\x93" : "[x]";
    case MotionStepState::Failed:
        return Unicode ? "\xE2\x9C\x95" : "[!]";
    case MotionStepState::Cancelled:
        return Unicode ? "\xE2\x8F\xB9" : "[-]";
    }
    return Unicode ? "\xE2\x97\x8B" : "o";
}

std::string MotionController::RenderSteps(const std::vector<MotionStep>& CurrentSteps) const
{
    std::string Output;
    for (const MotionStep& Step : CurrentSteps)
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

MotionAnimator::MotionAnimator(const Renderer& Target, bool IsEnabled, bool UseColor)
    : Output(Target)
    , Enabled(IsEnabled)
    , Colored(UseColor)
    , Motion(DetectReducedMotion())
    , Steps{{"Preparing request", MotionStepState::Active},
            {"Waiting for model", MotionStepState::Pending},
            {"Receiving response", MotionStepState::Pending}}
{
}

MotionAnimator::~MotionAnimator()
{
    StopWorker();
    if (Started)
    {
        Output.FinishActivity();
    }
}

void MotionAnimator::Start()
{
    if (!Enabled || Started)
    {
        return;
    }
    Started = true;
    Running = true;
    {
        const std::lock_guard Lock(StateMutex);
        Motion.SetState(MotionState::Thinking);
        Output.ShowActivityFrame(BuildLines());
    }
    if (!Motion.IsReducedMotion())
    {
        Worker = std::thread([this] { Run(); });
    }
}

void MotionAnimator::Update(MotionPhase Phase)
{
    if (!Enabled || !Started || StreamingStarted)
    {
        return;
    }
    const std::lock_guard Lock(StateMutex);
    switch (Phase)
    {
    case MotionPhase::Preparing:
        Motion.SetState(MotionState::Thinking);
        Steps[0].State = MotionStepState::Active;
        Steps[1].State = MotionStepState::Pending;
        Steps[2].State = MotionStepState::Pending;
        Activity = "preparing";
        break;
    case MotionPhase::WaitingForModel:
        Motion.SetState(MotionState::Thinking);
        Steps[0].State = MotionStepState::Complete;
        Steps[1].State = MotionStepState::Active;
        Steps[2].State = MotionStepState::Pending;
        Activity = "thinking";
        break;
    case MotionPhase::Tool:
        Motion.SetState(MotionState::Tool);
        Steps[0].State = MotionStepState::Complete;
        Steps[1].State = MotionStepState::Active;
        Steps[2].State = MotionStepState::Pending;
        Activity = "checking status";
        break;
    case MotionPhase::Responding:
        Motion.SetState(MotionState::Responding);
        Steps[0].State = MotionStepState::Complete;
        Steps[1].State = MotionStepState::Complete;
        Steps[2].State = MotionStepState::Active;
        Activity = "responding";
        break;
    }
    Output.ShowActivityFrame(BuildLines());
}

void MotionAnimator::BeginStreaming()
{
    if (!Enabled || !Started || StreamingStarted)
    {
        return;
    }
    StopWorker();
    Output.FinishActivity();
    StreamingStarted = true;
}

void MotionAnimator::Finish(bool Succeeded, bool Cancelled)
{
    StopWorker();
    if (!Enabled)
    {
        Output.ShowLine("");
        Started = false;
        return;
    }
    if (!Started)
    {
        return;
    }

    if (StreamingStarted)
    {
        Output.ShowLine("");
    }

    {
        const std::lock_guard Lock(StateMutex);
        Motion.SetState(MotionState::Idle);
        Activity = Succeeded ? "response ready" : Cancelled ? "stopped" : "request failed";
        for (MotionStep& Step : Steps)
        {
            if (Succeeded)
            {
                Step.State = MotionStepState::Complete;
            }
            else if (Step.State == MotionStepState::Active)
            {
                Step.State = Cancelled ? MotionStepState::Cancelled : MotionStepState::Failed;
            }
        }
        Output.ShowActivityFrame(BuildLines());
    }
    Output.FinishActivity();
    Started = false;
}

void MotionAnimator::Run()
{
    while (Running.load())
    {
        {
            const std::lock_guard Lock(StateMutex);
            if (!Running.load())
            {
                break;
            }
            Motion.Advance();
            Output.ShowActivityFrame(BuildLines());
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(110));
    }
}

std::vector<std::string> MotionAnimator::BuildLines() const
{
    const int Columns = ActivityColumns();
    Canvas Screen(Columns, 4);
    Screen.Write(0, 0, Motion.GeometricFrame(), Color::Accent);
    Screen.Write(2, 0, "Wryden", Color::Accent);
    Screen.Write(10, 0, Motion.ThinkingFrame(), Color::Accent);
    Screen.Write(12, 0, Activity);

    const bool Compact = Columns < 46;
    const std::array<std::string_view, 3> Labels =
        Activity == "checking status"
            ? Compact ? std::array<std::string_view, 3>{"Prepare", "Check model", "Dashboard"}
                      : std::array<std::string_view, 3>{"Preparing status", "Checking model", "Refreshing dashboard"}
        : Compact ? std::array<std::string_view, 3>{"Prepare", "Model", "Reply"}
                  : std::array<std::string_view, 3>{"Preparing request", "Waiting for model", "Receiving response"};
    for (std::size_t Index = 0; Index < Steps.size(); ++Index)
    {
        Screen.Write(1, static_cast<int>(Index) + 1, Motion.StepIndicator(Steps[Index].State), Color::Accent);
        Screen.Write(3, static_cast<int>(Index) + 1, Labels[Index]);
    }
    return Screen.Lines(Colored);
}

void MotionAnimator::StopWorker()
{
    Running = false;
    if (Worker.joinable())
    {
        Worker.join();
    }
}

bool DetectUnicodeTerminal()
{
    if (EnvironmentEnabled("WRYDEN_NO_UNICODE") || EnvironmentEnabled("NO_UNICODE"))
    {
        return false;
    }
    for (const char* Variable : {"LC_ALL", "LC_CTYPE", "LANG"})
    {
        const char* Value = std::getenv(Variable);
        if (Value != nullptr)
        {
            const std::string_view Locale(Value);
            if (Locale.find("UTF-8") != std::string_view::npos ||
                Locale.find("utf8") != std::string_view::npos ||
                Locale.find("UTF8") != std::string_view::npos)
            {
                return true;
            }
        }
    }
    return false;
}

bool DetectReducedMotion()
{
    return EnvironmentEnabled("WRYDEN_REDUCED_MOTION") || EnvironmentEnabled("NO_MOTION");
}

}

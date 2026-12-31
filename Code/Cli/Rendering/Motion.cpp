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
    return std::max(std::min(TerminalColumns() - 1, 160), 1);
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
{
}

MotionAnimator::~MotionAnimator()
{
    StopWorker();
    if (Visible)
    {
        Output.ClearActivity();
    }
}

void MotionAnimator::Start()
{
    Started = true;
}

void MotionAnimator::Update(MotionPhase Phase)
{
    if (!Enabled || !Started || StreamingStarted)
    {
        return;
    }
    StopWorker();
    if (Phase == MotionPhase::Preparing)
    {
        if (Visible)
        {
            Output.ClearActivity();
            Visible = false;
        }
        Activity.clear();
        return;
    }

    MotionState NextState = MotionState::Thinking;
    switch (Phase)
    {
    case MotionPhase::Preparing:
        return;
    case MotionPhase::WaitingForModel:
        NextState = MotionState::Thinking;
        Activity = "Thinking";
        break;
    case MotionPhase::Tool:
        NextState = MotionState::Tool;
        Activity = "Checking status";
        break;
    case MotionPhase::Responding:
        NextState = MotionState::Responding;
        Activity = "Receiving response";
        break;
    }
    {
        const std::lock_guard Lock(StateMutex);
        Motion.SetState(NextState);
        Output.ShowActivityFrame(BuildLines());
        Visible = true;
    }
    if (Phase != MotionPhase::Responding && !Motion.IsReducedMotion())
    {
        Running = true;
        Worker = std::thread([this] { Run(); });
    }
}

void MotionAnimator::BeginStreaming()
{
    if (!Enabled || !Started || StreamingStarted)
    {
        return;
    }
    StopWorker();
    if (Visible)
    {
        Output.ClearActivity();
        Visible = false;
    }
    StreamingStarted = true;
}

void MotionAnimator::Finish()
{
    StopWorker();
    if (Visible)
    {
        Output.ClearActivity();
        Visible = false;
    }
    Started = false;
    StreamingStarted = false;
    Motion.Reset();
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
    Canvas Screen(Columns, 1);
    const std::string Label = Columns < 30
                                  ? Motion.GetState() == MotionState::Tool ? "Check status"
                                  : Motion.GetState() == MotionState::Responding ? "Receiving"
                                                                                 : "Thinking"
                                  : Activity;
    const std::string Frame = Motion.GetState() == MotionState::Tool
                                  ? std::string(Motion.SpinnerFrame())
                                  : std::string(Motion.GeometricFrame());
    const std::string Indicator = Frame + " " + Label;
    Screen.Write(std::max(Columns - DisplayWidth(Indicator), 0), 0, Indicator, Color::Accent);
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

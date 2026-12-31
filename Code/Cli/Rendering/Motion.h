#pragma once

#include <PCH/PCH.h>

namespace Rui
{

class Renderer;

enum class MotionState
{
    Idle,
    Thinking,
    Tool,
    Responding
};

enum class MotionStepState
{
    Pending,
    Active,
    Complete,
    Failed,
    Cancelled
};

struct MotionStep
{
    std::string Label;
    MotionStepState State = MotionStepState::Pending;
};

enum class MotionPhase
{
    Preparing,
    WaitingForModel,
    Tool,
    Responding
};

class MotionController
{
public:
    explicit MotionController(bool ReducedMotion = false);

    void SetState(MotionState State);
    void SetUnicode(bool Enabled);
    void Advance();

    MotionState GetState() const;
    bool IsReducedMotion() const;
    std::string_view GeometricFrame() const;
    std::string_view SpinnerFrame() const;
    std::string_view ThinkingFrame() const;
    std::string StepIndicator(MotionStepState State) const;
    std::string RenderSteps(const std::vector<MotionStep>& Steps) const;
    void Reset();

private:
    MotionState State = MotionState::Idle;
    bool ReducedMotion = false;
    bool Unicode = true;
    std::size_t FrameIndex = 0;
};

class MotionAnimator
{
public:
    MotionAnimator(const Renderer& Output, bool Enabled, bool Colored);
    ~MotionAnimator();

    MotionAnimator(const MotionAnimator&) = delete;
    MotionAnimator& operator=(const MotionAnimator&) = delete;

    void Start();
    void Update(MotionPhase Phase);
    void BeginStreaming();
    void Finish(bool Succeeded, bool Cancelled);

private:
    void Run();
    std::vector<std::string> BuildLines() const;
    void StopWorker();

    const Renderer& Output;
    bool Enabled;
    bool Colored;
    bool Started = false;
    bool StreamingStarted = false;
    std::atomic<bool> Running = false;
    std::mutex StateMutex;
    std::thread Worker;
    MotionController Motion;
    std::vector<MotionStep> Steps;
    std::string Activity = "thinking";
};

bool DetectUnicodeTerminal();
bool DetectReducedMotion();

}

#pragma once

#include <PCH/PCH.h>

namespace Rui
{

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
    Failed
};

struct MotionStep
{
    std::string Label;
    MotionStepState State = MotionStepState::Pending;
};

class MotionController
{
public:
    explicit MotionController(bool ReducedMotion = false);

    void SetState(MotionState State);
    void SetUnicode(bool Enabled);
    void Advance();

    MotionState GetState() const;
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

bool DetectUnicodeTerminal();
bool DetectReducedMotion();

}

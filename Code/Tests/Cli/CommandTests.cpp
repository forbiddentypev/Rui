#include <PCH/PCH.h>

#include <Cli/Cli.h>

#include "Tests/Support/Check.h"

int main()
{
    using Wryden::DispatchCommand;
    using Wryden::Testing::Check;

    Check(DispatchCommand("").Message.empty(), "empty line is ignored");
    Check(DispatchCommand(" \t ").Message.empty(), "blank line is ignored");
    Check(DispatchCommand("/exit").ShouldExit, "/exit exits");
    Check(DispatchCommand("  /quit  ").ShouldExit, "/quit exits with spaces");
    Check(!DispatchCommand("/help").ShouldExit, "/help stays");
    Check(DispatchCommand("/help").Output.find("/chats") != std::string::npos, "/help lists chats");
    Check(DispatchCommand("/clear").ClearHistory, "/clear clears");
    Check(DispatchCommand("/new").ClearHistory, "/new starts a new chat");
    Check(DispatchCommand("/chats").ListChats, "/chats asks for a listing");
    Check(DispatchCommand("/open 2").OpenChat == 2, "/open parses a number");
    Check(DispatchCommand("  /open   12  ").OpenChat == 12, "/open allows spaces");
    Check(DispatchCommand("/open").Output.starts_with("Usage:"), "/open needs a number");
    Check(!DispatchCommand("/open").OpenChat, "/open without a number does nothing");
    Check(DispatchCommand("/open abc").Output.starts_with("Usage:"), "/open rejects text");
    Check(DispatchCommand("/open 0").Output.starts_with("Usage:"), "/open rejects zero");
    Check(DispatchCommand("/open -1").Output.starts_with("Usage:"), "/open rejects minus");
    Check(DispatchCommand("/open 999999999999999999999999999999").Output.starts_with("Usage:"),
          "/open rejects overflow");
    Check(DispatchCommand("/delete 3").DeleteChat == 3, "/delete parses a number");
    Check(DispatchCommand("/delete").Output.starts_with("Usage:"), "/delete needs a number");
    Check(DispatchCommand("/delete x").Output.starts_with("Usage:"), "/delete rejects text");
    Check(DispatchCommand("/version").Output.starts_with("Wryden "), "/version names Wryden");
    Check(DispatchCommand("/nothing").Output.starts_with("Unknown command"), "unknown command");
    Check(DispatchCommand("/nothing").Message.empty(), "unknown command is not sent");
    Check(DispatchCommand("  hello ").Message == "hello", "text goes to the model");
    Check(DispatchCommand("/status").ShowStatus, "/status asks for the status");
    Check(DispatchCommand("/Mix").Output == "Mixed mode is not available yet.", "/Mix is honest");
    for (const std::string& Name : Wryden::CommandNames())
    {
        const auto Result = DispatchCommand(Name);
        Check(Result.Message.empty() && !Result.Output.starts_with("Unknown"), "listed command is known");
    }

    Wryden::MotionController Motion(true);
    Motion.SetState(Wryden::MotionState::Thinking);
    Check(!Motion.GeometricFrame().empty(), "thinking motion has a frame");
    Motion.SetState(Wryden::MotionState::Tool);
    Check(!Motion.SpinnerFrame().empty(), "tool motion has a spinner");
    Wryden::MotionController AsciiMotion(true);
    AsciiMotion.SetUnicode(false);
    Check(AsciiMotion.GeometricFrame() == "#" && AsciiMotion.SpinnerFrame() == "-",
          "reduced-motion indicators have fixed-width ASCII fallbacks");
    Check(AsciiMotion.StepIndicator(Wryden::MotionStepState::Failed) == "[!]",
          "failed steps have an ASCII fallback");
    const std::vector<Wryden::MotionStep> Steps{
        {"Understanding request", Wryden::MotionStepState::Complete},
        {"Searching project files", Wryden::MotionStepState::Active},
        {"Preparing response", Wryden::MotionStepState::Pending}};
    const std::string StepsView = Motion.RenderSteps(Steps);
    Check(StepsView.find("Understanding request") != std::string::npos &&
              StepsView.find("Preparing response") != std::string::npos,
          "step tracker renders pending and completed operations");

    std::ostringstream AnimatedOutput;
    Wryden::Renderer AnimatedRenderer(AnimatedOutput);
    Wryden::MotionAnimator Animator(AnimatedRenderer, true, false);
    Animator.Start();
    Check(AnimatedOutput.str().empty(), "starting an operation does not show a default animation");
    Animator.Update(Wryden::MotionPhase::Preparing);
    Check(AnimatedOutput.str().empty(), "preparation does not show model-thinking animation");
    Animator.Update(Wryden::MotionPhase::WaitingForModel);
    const std::string ThinkingText = AnimatedOutput.str();
    const int PromptWidth = std::max(std::min(Wryden::TerminalColumns() - 1, 160), 20);
    const std::string ThinkingFrame = Wryden::DetectUnicodeTerminal() ? "\xE2\x97\x87" : "o";
    const auto LabelColumn = [](const std::string& Text, std::string_view Label)
    {
        const std::size_t LabelAt = Text.rfind(Label);
        const std::size_t ClearAt = Text.rfind("\x1b[2K", LabelAt);
        const std::size_t LineStart = ClearAt == std::string::npos ? 0 : ClearAt + 4;
        return LabelAt == std::string::npos
                   ? -1
                   : Wryden::DisplayWidth(std::string_view(Text).substr(LineStart, LabelAt - LineStart));
    };
    const int ThinkingColumn = LabelColumn(ThinkingText, "Thinking");
    Check(ThinkingColumn + Wryden::DisplayWidth("Thinking") == PromptWidth - 2 &&
              ThinkingText.find("Receiving response") == std::string::npos,
          "thinking indicator is right-aligned and appears only while waiting for the model");
    Animator.Update(Wryden::MotionPhase::Responding);
    const std::string ReceivingText = AnimatedOutput.str();
    const int ReceivingColumn = LabelColumn(ReceivingText, "Receiving response");
    Check(ReceivingColumn + Wryden::DisplayWidth("Receiving response") == PromptWidth - 2,
          "receiving indicator appears at the first response token");
    Animator.BeginStreaming();
    AnimatedRenderer.ShowToken("streamed");
    Animator.Finish();
    const std::string AnimatedText = AnimatedOutput.str();
    const std::size_t ReceivingAt = AnimatedText.rfind("Receiving response");
    const std::size_t ClearedAt = AnimatedText.find("\x1b[2K", ReceivingAt);
    const std::size_t StreamedAt = AnimatedText.find("streamed");
    Check(AnimatedText.find("streamed") != std::string::npos &&
              AnimatedText.find("response ready") == std::string::npos &&
              AnimatedText.find("Preparing request") == std::string::npos &&
              ClearedAt != std::string::npos && ClearedAt < StreamedAt,
          "activity indicator is cleared and does not remain in streamed output");
    Check(AnimatedText.find("Receiving response", StreamedAt) == std::string::npos &&
              AnimatedText.find("Thinking", StreamedAt) == std::string::npos,
          "prompt activity panel is not left in the response");

    std::ostringstream ResponseOutput;
    Wryden::Renderer ResponseRenderer(ResponseOutput);
    ResponseRenderer.ShowToken("last words\ncontinued");
    ResponseRenderer.FinishResponse();
    ResponseRenderer.ShowPrompt();
    const std::string Rail = Wryden::DetectUnicodeTerminal() ? "\xE2\x94\x82" : "|";
    Check(ResponseOutput.str().ends_with(Rail + "    last words\n" + Rail + "    continued\nwryden> "),
          "streamed response lines stay indented and the next prompt follows them");

    std::ostringstream NewlineResponseOutput;
    Wryden::Renderer NewlineResponseRenderer(NewlineResponseOutput);
    NewlineResponseRenderer.ShowToken("answer\n");
    NewlineResponseRenderer.FinishResponse();
    NewlineResponseRenderer.ShowPrompt();
    Check(NewlineResponseOutput.str() == Rail + "    answer\nwryden> ",
          "response finalization does not add an extra blank line");

    std::ostringstream ColoredResponseOutput;
    Wryden::Renderer ColoredResponseRenderer(ColoredResponseOutput, true, true);
    ColoredResponseRenderer.ShowAssistantMessage("white response");
    const int ResponseRailColumn = std::clamp(Wryden::TerminalColumns() - 1, 20, 160);
    Check(ColoredResponseOutput.str().find("\x1b[38;2;216;216;242m") != std::string::npos &&
              ColoredResponseOutput.str().find("\x1b[s\x1b[" + std::to_string(ResponseRailColumn) + "G") !=
                  std::string::npos,
          "assistant text remains light inside the responsive teal frame");

    std::ostringstream WrappedResponseOutput;
    Wryden::Renderer WrappedResponseRenderer(WrappedResponseOutput);
    WrappedResponseRenderer.ShowAssistantMessage(std::string(500, 'x'));
    const std::string WrappedResponse = WrappedResponseOutput.str();
    const int ResponseWidth = std::clamp(Wryden::TerminalColumns() - 1, 20, 160);
    std::size_t LineStart = 0;
    while (LineStart < WrappedResponse.size())
    {
        const std::size_t LineEnd = WrappedResponse.find('\n', LineStart);
        const std::string_view Line(WrappedResponse.data() + LineStart,
                                    (LineEnd == std::string::npos ? WrappedResponse.size() : LineEnd) -
                                        LineStart);
        Check(Wryden::DisplayWidth(Line) <= ResponseWidth,
              "assistant response wrapping stays within the terminal width");
        LineStart = LineEnd == std::string::npos ? WrappedResponse.size() : LineEnd + 1;
    }

    Wryden::LineBuffer Buffer;
    Buffer.Insert("h\xC3\xA9");
    Buffer.Backspace();
    Check(Buffer.GetText() == "h", "backspace removes a whole UTF-8 character");
    Check(Buffer.Take() == "h" && Buffer.GetText().empty(), "take empties the line");
    Buffer.Insert("draft");
    Buffer.Previous();
    Check(Buffer.GetText() == "h", "up recalls history");
    Buffer.Next();
    Check(Buffer.GetText() == "draft", "down restores the draft");
    Buffer.Clear();
    Buffer.Insert("/he");
    Check(Buffer.Complete(Wryden::CommandNames()).empty() && Buffer.GetText() == "/help", "tab completes");
    Buffer.Clear();
    Buffer.Insert("/c");
    Check(Buffer.Complete(Wryden::CommandNames()).size() > 1, "tab lists several matches");

    Wryden::HomeInfo Home;
    Home.Version = "0.1.0";
    Home.ModelName = std::string(200, 'm');
    Home.UserName = "Ahmed-Elmustafa";
    Wryden::PromptInfo Prompt;
    Prompt.Input = std::string(300, 'x');
    Prompt.Cursor = Prompt.Input.size();
    const std::string FrameEdge = Wryden::DetectUnicodeTerminal() ? "\xE2\x95\xAD" : "+";
    const std::string FrameEnd = Wryden::DetectUnicodeTerminal() ? "\xE2\x95\xAE" : "+";
    const auto Bubble = Wryden::BuildUserBubble(std::string(120, 'x'), 32, false);
    const std::size_t BubbleLeft = Bubble.front().find(FrameEdge);
    const std::size_t BubbleRight = Bubble.front().rfind(FrameEnd);
    Check(Bubble.size() > 5 && Bubble.front().starts_with(Rail) && BubbleLeft > 0 &&
              BubbleRight > BubbleLeft && Bubble.front().ends_with(Rail),
          "user messages render inside a rounded, framed bubble");
    const auto ShortBubble = Wryden::BuildUserBubble("Hi", 40, false);
    Check(ShortBubble.front().find(FrameEdge) > 20,
          "short user messages stay in compact, right-aligned bubbles");
    const auto ColoredBubble = Wryden::BuildUserBubble("white text", 32, true);
    std::string ColoredBubbleText;
    for (const std::string& Line : ColoredBubble)
    {
        ColoredBubbleText += Line;
    }
    Check(ColoredBubbleText.find("\x1b[38;2;37;143;145m") != std::string::npos &&
              ColoredBubbleText.find("\x1b[38;2;216;216;242m") != std::string::npos,
          "user bubble edges are teal and message text remains light");
    for (const std::string& Line : Bubble)
    {
        Check(Wryden::DisplayWidth(Line) <= 32, "user message bubble wraps within its terminal width");
    }

    for (int Columns = 20; Columns <= 160; ++Columns)
    {
        for (const std::string& Line : Wryden::BuildHomeScreen(Home, Columns, false))
        {
            Check(Wryden::DisplayWidth(Line) <= Columns, "home screen fits");
        }
        for (const std::string& Line : Wryden::BuildUserBubble("Responsive user message", Columns, false))
        {
            Check(Wryden::DisplayWidth(Line) <= Columns, "user bubble fits");
        }
        const auto View = Wryden::BuildPrompt(Prompt, Columns, false);
        for (const std::string& Line : View.Lines)
        {
            Check(Wryden::DisplayWidth(Line) <= Columns, "prompt fits");
        }
        Check(View.Lines.front().starts_with(Rail) && View.Lines.front().ends_with(Rail),
              "prompt continues the responsive side frame");
        Check(View.CursorColumn < Columns, "cursor stays visible");
    }
    return Wryden::Testing::Finish();
}

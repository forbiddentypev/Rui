#include <PCH/PCH.h>

#include <Cli/Cli.h>

#include "Tests/Support/Check.h"

int main()
{
    using Rui::DispatchCommand;
    using Rui::Testing::Check;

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
    for (const std::string& Name : Rui::CommandNames())
    {
        const auto Result = DispatchCommand(Name);
        Check(Result.Message.empty() && !Result.Output.starts_with("Unknown"), "listed command is known");
    }

    Rui::MotionController Motion(true);
    Motion.SetState(Rui::MotionState::Thinking);
    Check(!Motion.GeometricFrame().empty(), "thinking motion has a frame");
    Motion.SetState(Rui::MotionState::Tool);
    Check(!Motion.SpinnerFrame().empty(), "tool motion has a spinner");
    Rui::MotionController AsciiMotion(true);
    AsciiMotion.SetUnicode(false);
    Check(AsciiMotion.GeometricFrame() == "#" && AsciiMotion.SpinnerFrame() == "-",
          "reduced-motion indicators have fixed-width ASCII fallbacks");
    Check(AsciiMotion.StepIndicator(Rui::MotionStepState::Failed) == "[!]",
          "failed steps have an ASCII fallback");
    const std::vector<Rui::MotionStep> Steps{
        {"Understanding request", Rui::MotionStepState::Complete},
        {"Searching project files", Rui::MotionStepState::Active},
        {"Preparing response", Rui::MotionStepState::Pending}};
    const std::string StepsView = Motion.RenderSteps(Steps);
    Check(StepsView.find("Understanding request") != std::string::npos &&
              StepsView.find("Preparing response") != std::string::npos,
          "step tracker renders pending and completed operations");

    std::ostringstream AnimatedOutput;
    Rui::Renderer AnimatedRenderer(AnimatedOutput);
    Rui::MotionAnimator Animator(AnimatedRenderer, true, false);
    Animator.Start();
    Check(AnimatedOutput.str().empty(), "starting an operation does not show a default animation");
    Animator.Update(Rui::MotionPhase::Preparing);
    Check(AnimatedOutput.str().empty(), "preparation does not show model-thinking animation");
    Animator.Update(Rui::MotionPhase::WaitingForModel);
    const std::string ThinkingText = AnimatedOutput.str();
    const int PromptWidth = std::max(std::min(Rui::TerminalColumns() - 1, 160), 20);
    const std::string ThinkingFrame = Rui::DetectUnicodeTerminal() ? "\xE2\x97\x87" : "o";
    const auto LabelColumn = [](const std::string& Text, std::string_view Label)
    {
        const std::size_t LabelAt = Text.rfind(Label);
        const std::size_t ClearAt = Text.rfind("\x1b[2K", LabelAt);
        const std::size_t LineStart = ClearAt == std::string::npos ? 0 : ClearAt + 4;
        return LabelAt == std::string::npos
                   ? -1
                   : Rui::DisplayWidth(std::string_view(Text).substr(LineStart, LabelAt - LineStart));
    };
    const int ThinkingColumn = LabelColumn(ThinkingText, "Thinking");
    Check(ThinkingColumn + Rui::DisplayWidth("Thinking") == PromptWidth - 2 &&
              ThinkingText.find("Receiving response") == std::string::npos,
          "thinking indicator is right-aligned and appears only while waiting for the model");
    Animator.Update(Rui::MotionPhase::Responding);
    const std::string ReceivingText = AnimatedOutput.str();
    const int ReceivingColumn = LabelColumn(ReceivingText, "Receiving response");
    Check(ReceivingColumn + Rui::DisplayWidth("Receiving response") == PromptWidth - 2,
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
    Rui::Renderer ResponseRenderer(ResponseOutput);
    ResponseRenderer.ShowToken("last words");
    ResponseRenderer.FinishResponse();
    ResponseRenderer.ShowPrompt();
    Check(ResponseOutput.str().ends_with("last words\nwryden> "),
          "the next prompt starts below the final response line");

    std::ostringstream NewlineResponseOutput;
    Rui::Renderer NewlineResponseRenderer(NewlineResponseOutput);
    NewlineResponseRenderer.ShowToken("answer\n");
    NewlineResponseRenderer.FinishResponse();
    NewlineResponseRenderer.ShowPrompt();
    Check(NewlineResponseOutput.str() == "answer\nwryden> ",
          "response finalization does not add an extra blank line");

    Rui::LineBuffer Buffer;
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
    Check(Buffer.Complete(Rui::CommandNames()).empty() && Buffer.GetText() == "/help", "tab completes");
    Buffer.Clear();
    Buffer.Insert("/c");
    Check(Buffer.Complete(Rui::CommandNames()).size() > 1, "tab lists several matches");

    Rui::HomeInfo Home;
    Home.Version = "0.1.0";
    Home.ModelName = std::string(200, 'm');
    Home.UserName = "Ahmed-Elmustafa";
    Rui::PromptInfo Prompt;
    Prompt.Input = std::string(300, 'x');
    Prompt.Cursor = Prompt.Input.size();
    for (int Columns = 20; Columns <= 160; ++Columns)
    {
        for (const std::string& Line : Rui::BuildHomeScreen(Home, Columns, false))
        {
            Check(Rui::DisplayWidth(Line) <= Columns, "home screen fits");
        }
        const auto View = Rui::BuildPrompt(Prompt, Columns, false);
        for (const std::string& Line : View.Lines)
        {
            Check(Rui::DisplayWidth(Line) <= Columns, "prompt fits");
        }
        Check(View.CursorColumn < Columns, "cursor stays visible");
    }
    return Rui::Testing::Finish();
}

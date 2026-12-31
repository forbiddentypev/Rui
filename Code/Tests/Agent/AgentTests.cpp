#include <PCH/PCH.h>

#include <Agent/Agent.h>
#include <Chats/Chats.h>

#include "Tests/Support/Check.h"

namespace
{

class FakeModel : public Rui::ModelClient
{
public:
    std::optional<Rui::ModelInfo> GetInfo() override
    {
        return Rui::ModelInfo{"Fake", 0};
    }

    Rui::GenerationResult Generate(const std::vector<Rui::ChatMessage>& Messages,
                                   const Rui::TokenCallback& OnToken,
                                   const std::atomic<bool>&) override
    {
        SeenMessages = Messages.size();
        if (OnGenerate)
        {
            OnGenerate(Messages);
        }
        if (!Token.empty())
        {
            OnToken(Token);
        }
        return Result;
    }

    std::string Token = "Hi";
    Rui::GenerationResult Result{true, false, {}};
    std::size_t SeenMessages = 0;
    std::function<void(const std::vector<Rui::ChatMessage>&)> OnGenerate;
};

std::filesystem::path MakeTempDirectory(std::string_view Name)
{
    const auto Unique = std::chrono::steady_clock::now().time_since_epoch().count();
    auto Path = std::filesystem::temp_directory_path() /
                (std::string(Name) + "-" + std::to_string(Unique));
    std::filesystem::remove_all(Path);
    std::filesystem::create_directories(Path);
    return Path;
}

}

int main()
{
    using Rui::MessageRole;
    using Rui::Testing::Check;

    const auto Temp = MakeTempDirectory("RuiAgentTests");
    Rui::ChatSessionManager Chats(Temp);
    FakeModel Model;
    std::vector<std::string> SaveErrors;
    Rui::AgentLoop Agent(Model, Chats, [&](std::string_view Error) { SaveErrors.emplace_back(Error); });
    const std::atomic<bool> Cancel = false;
    const auto Ignore = [](std::string_view) {};

    // The question reaches disk before the model is called.
    Model.OnGenerate = [&](const std::vector<Rui::ChatMessage>&)
    {
        std::string Error;
        const auto Saved = Chats.GetStorage().Load(Agent.GetChatId(), Error);
        Check(Error.empty() && Saved.size() == 1 && Saved[0].Role == MessageRole::User &&
              Saved[0].Content == "one", "user message is saved before the model runs");
    };
    std::vector<Rui::AgentProgress> Progress;
    Agent.Respond("one", Ignore, Cancel, [&](Rui::AgentProgress Step) { Progress.push_back(Step); });
    Check(Progress == std::vector<Rui::AgentProgress>{Rui::AgentProgress::Preparing,
                                                       Rui::AgentProgress::WaitingForModel,
                                                       Rui::AgentProgress::Responding,
                                                       Rui::AgentProgress::Completed},
          "agent reports preparation, model wait, streaming and completion");
    Progress.clear();
    Model.OnGenerate = {};
    Check(Agent.GetHistory().size() == 2, "a reply is remembered");
    Check(SaveErrors.empty(), "no save errors");

    Agent.Respond("two", Ignore, Cancel);
    Check(Model.SeenMessages == 3, "history is sent");

    const std::string FirstId = Agent.GetChatId();
    std::string Error;
    Check(Chats.Load(FirstId, Error).size() == 4, "both turns are on disk");
    Check(Error.empty(), "load succeeds");

    Model.Result = {false, false, "broken"};
    Agent.Respond("three", Ignore, Cancel, [&](Rui::AgentProgress Step) { Progress.push_back(Step); });
    Check(Progress.back() == Rui::AgentProgress::Failed, "agent reports failed generation");
    Progress.clear();
    Check(Agent.GetHistory().size() == 4, "a failed turn is forgotten");
    Check(Chats.GetStorage().Load(FirstId, Error).size() == 5, "the failed question was saved");
    Check(Chats.Load(FirstId, Error).size() == 4, "an unanswered user message is dropped on load");

    Model.Result = {false, true, {}};
    Agent.Respond("four", Ignore, Cancel);
    Check(Agent.GetHistory().size() == 6, "a cancelled partial reply is kept");
    Model.Token.clear();
    Progress.clear();
    Agent.Respond("five", Ignore, Cancel, [&](Rui::AgentProgress Step) { Progress.push_back(Step); });
    Check(Progress.back() == Rui::AgentProgress::Cancelled, "agent reports cancellation before a token");
    Check(std::find(Progress.begin(), Progress.end(), Rui::AgentProgress::Responding) == Progress.end(),
          "agent does not report streaming before receiving a token");
    Check(Agent.GetHistory().size() == 6, "a cancelled empty reply is forgotten");

    // Opening a chat replaces what is sent to the model.
    Check(Agent.OpenChat(FirstId, Error) && Error.empty(), "opening a chat succeeds");
    Check(Agent.GetHistory().size() == 6, "loaded history replaces the conversation");
    Check(Agent.GetChatId() == FirstId, "opening selects the chat id");

    Agent.StartNewChat();
    Check(Agent.GetHistory().empty(), "starting a new chat clears the history");
    Check(Agent.GetChatId() != FirstId, "starting a new chat gets a new id");
    Check(Chats.Load(FirstId, Error).size() == 6, "the old chat is still saved");

    const std::vector<Rui::ChatMessage> History = {
        {MessageRole::System, "rules"},
        {MessageRole::User, std::string(100, 'a')},
        {MessageRole::Assistant, "old"},
        {MessageRole::User, "new"}};
    const auto Context = Rui::BuildContext(History, 10);
    Check(Context.size() == 2, "old turns are dropped");
    Check(Context.front().Role == MessageRole::System, "system message is kept");
    Check(Context.back().Content == "new", "newest message is kept");
    Check(Rui::BuildContext(History, 0).size() == 4, "unknown limit keeps all");
    Check(Rui::BuildContext(History, 1000).size() == 4, "large limit keeps all");

    std::filesystem::remove_all(Temp);
    return Rui::Testing::Finish();
}

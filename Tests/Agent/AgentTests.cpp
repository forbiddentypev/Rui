#include <PCH/PCH.h>

#include <Agent/Agent.h>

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
        if (!Token.empty())
        {
            OnToken(Token);
        }
        return Result;
    }

    std::string Token = "Hi";
    Rui::GenerationResult Result{true, false, {}};
    std::size_t SeenMessages = 0;
};

}

int main()
{
    using Rui::MessageRole;
    using Rui::Testing::Check;

    FakeModel Model;
    Rui::AgentLoop Agent(Model);
    const std::atomic<bool> Cancel = false;
    const auto Ignore = [](std::string_view) {};

    Agent.Respond("one", Ignore, Cancel);
    Check(Agent.GetHistory().size() == 2, "a reply is remembered");
    Agent.Respond("two", Ignore, Cancel);
    Check(Model.SeenMessages == 3, "history is sent");

    Model.Result = {false, false, "broken"};
    Agent.Respond("three", Ignore, Cancel);
    Check(Agent.GetHistory().size() == 4, "a failed turn is forgotten");

    Model.Result = {false, true, {}};
    Agent.Respond("four", Ignore, Cancel);
    Check(Agent.GetHistory().size() == 6, "a cancelled partial reply is kept");
    Model.Token.clear();
    Agent.Respond("five", Ignore, Cancel);
    Check(Agent.GetHistory().size() == 6, "a cancelled empty reply is forgotten");

    Agent.Clear();
    Check(Agent.GetHistory().empty(), "clear forgets everything");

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
    return Rui::Testing::Finish();
}

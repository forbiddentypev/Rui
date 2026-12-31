#include <PCH/PCH.h>

#include <Chats/Chats.h>

#include "Tests/Support/Check.h"

namespace
{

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
    using Wryden::ChatSessionManager;
    using Wryden::ChatStorage;
    using Wryden::ChatMessage;
    using Wryden::MessageRole;
    using Wryden::Testing::Check;

    const auto Temp = MakeTempDirectory("WrydenChatsTests");
    const auto ChatsDir = Temp / "Chats";
    ChatStorage Storage(ChatsDir);
    std::string Error;

    // Quotes, newlines and emoji survive a round trip.
    const std::string Question = "Say \"hi\"\non two lines 🙂";
    const std::string Answer = "Line one\nLine two — \"ok\" 🎉";
    Check(Storage.Append("20261229-064500", {MessageRole::User, Question}, Error) && Error.empty(),
          "first message is saved");
    Check(Storage.Append("20261229-064500", {MessageRole::Assistant, Answer}, Error) && Error.empty(),
          "second message is appended");
    const auto Loaded = Storage.Load("20261229-064500", Error);
    Check(Error.empty() && Loaded.size() == 2, "two messages load back");
    Check(Loaded[0].Role == MessageRole::User && Loaded[0].Content == Question,
          "quotes, newlines and emoji are unchanged");
    Check(Loaded[1].Role == MessageRole::Assistant && Loaded[1].Content == Answer,
          "reply is unchanged");

    // Directories and files are private to the owner.
    const auto DirPerms = std::filesystem::status(ChatsDir).permissions() & std::filesystem::perms::all;
    const auto FilePerms = std::filesystem::status(ChatsDir / "20261229-064500.jsonl").permissions() &
                           std::filesystem::perms::all;
    Check(DirPerms == std::filesystem::perms::owner_all, "chats directory is 0700");
    Check(FilePerms == (std::filesystem::perms::owner_read | std::filesystem::perms::owner_write),
          "chat file is 0600");

    // A half-written last line is skipped, and the next append starts on a new line.
    {
        std::ofstream Broken(ChatsDir / "20261229-064500.jsonl", std::ios::app | std::ios::binary);
        Broken << "{\"role\":\"user\",\"content\":\"half";
    }
    const auto AfterBreak = Storage.Load("20261229-064500", Error);
    Check(AfterBreak.size() == 2, "half-written line is skipped");
    Check(Storage.Append("20261229-064500", {MessageRole::User, "after crash"}, Error) && Error.empty(),
          "append after a half-written line succeeds");
    const auto Repaired = Storage.Load("20261229-064500", Error);
    Check(Repaired.size() == 3 && Repaired[2].Content == "after crash",
          "new message loads after the damaged line");

    // Damaged lines anywhere else are skipped too, without crashing.
    {
        std::ofstream Messy(ChatsDir / "messy.jsonl", std::ios::binary);
        Messy << "not json\n"
              << "{\"role\":\"user\"}\n"
              << "{\"role\":\"unknown\",\"content\":\"x\"}\n"
              << "{\"role\":\"user\",\"content\":\"good\"}\n";
    }
    const auto Clean = Storage.Load("messy.jsonl", Error);
    Check(Clean.empty(), "an invalid id cannot be loaded");
    Check(Storage.Load("messy", Error).size() == 1 &&
          Storage.Load("messy", Error)[0].Content == "good",
          "damaged lines are skipped");

    // Id validation blocks traversal.
    Check(ChatStorage::IsValidId("20261229-064500-1"), "a normal id is accepted");
    Check(!ChatStorage::IsValidId("../x"), "parent traversal is rejected");
    Check(!ChatStorage::IsValidId("a/b"), "subdirectories are rejected");
    Check(!ChatStorage::IsValidId(".."), "dot dot is rejected");
    Check(!ChatStorage::IsValidId(""), "an empty id is rejected");
    Check(!ChatStorage::IsValidId("a\\b"), "backslash is rejected");
    Check(!Storage.Append("../x", {MessageRole::User, "hi"}, Error) && !Error.empty(),
          "append rejects traversal");
    Check(!Storage.Delete("../x", Error) && !Error.empty(), "delete rejects traversal");

    const auto SessionsTemp = MakeTempDirectory("WrydenSessionsTests");
    ChatSessionManager Sessions(SessionsTemp);
    const auto SessionsDir = SessionsTemp / "Chats";
    const std::string FirstId = Sessions.CreateId();
    const std::string SecondId = Sessions.CreateId();
    Check(FirstId != SecondId, "two chats in the same second get different ids");
    Check(!std::filesystem::exists(SessionsDir / (FirstId + ".jsonl")) &&
          !std::filesystem::exists(SessionsDir / (SecondId + ".jsonl")),
          "an empty chat creates no file");
    Check(Sessions.List(Error).empty() && Error.empty(), "no chats listed yet");

    // Unanswered user messages are dropped on load.
    auto& SessionsStorage = Sessions.GetStorage();
    Check(SessionsStorage.Append(FirstId, {MessageRole::User, std::string(80, 'x') + "\nmore"}, Error),
          "first user message saved");
    Check(SessionsStorage.Append(FirstId, {MessageRole::Assistant, "reply"}, Error), "first reply saved");
    Check(SessionsStorage.Append(FirstId, {MessageRole::User, "unanswered"}, Error), "unanswered question saved");
    const auto Cleaned = Sessions.Load(FirstId, Error);
    Check(Error.empty() && Cleaned.size() == 2, "unanswered user message is dropped on load");
    Check(Cleaned[0].Content == std::string(80, 'x') + "\nmore", "answered question is kept");

    Check(SessionsStorage.Append(SecondId, {MessageRole::User, "second chat"}, Error), "second chat saved");
    const auto Summaries = Sessions.List(Error);
    Check(Error.empty() && Summaries.size() == 2, "both chats are listed");
    Check(Summaries[0].Id == SecondId && Summaries[1].Id == FirstId, "newest chat comes first");
    Check(Summaries[0].Date.size() == 19, "date is readable");
    Check(Summaries[0].FirstMessage == "second chat", "preview uses the first user message");
    Check(Summaries[1].FirstMessage.size() == 63 && Summaries[1].FirstMessage.ends_with("..."),
          "preview is shortened to one line");
    Check(Summaries[1].FirstMessage.find('\n') == std::string::npos, "preview has no newline");

    // Control characters from disk are removed before display.
    Check(Wryden::SanitizeChatText("a\nb\tc\x1B[31m\x7F😀") == "abc[31m😀",
          "control characters are removed and emoji kept");

    // Deleting one chat leaves the others alone.
    Check(Sessions.Delete(SecondId, Error) && Error.empty(), "delete succeeds");
    Check(!std::filesystem::exists(SessionsDir / (SecondId + ".jsonl")), "deleted file is gone");
    Check(std::filesystem::exists(SessionsDir / (FirstId + ".jsonl")), "other chat is untouched");
    Check(Sessions.List(Error).size() == 1, "only one chat remains");

    std::filesystem::remove_all(SessionsTemp);
    std::filesystem::remove_all(Temp);
    return Wryden::Testing::Finish();
}

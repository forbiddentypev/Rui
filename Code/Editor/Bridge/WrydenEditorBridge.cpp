#include <PCH/PCH.h>

#include "WrydenEditorBridge.h"

#include <Core/Core.h>

#include <QDir>
#include <QMetaObject>
#include <QStandardPaths>
#include <QVariantMap>

namespace Wryden
{

WrydenEditorBridge::WrydenEditorBridge(QObject* Parent)
    : QObject(Parent)
{
#ifdef Q_OS_ANDROID
    const QString ConfigRoot = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    const QString DataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString CacheRoot = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (ConfigRoot.isEmpty() || DataRoot.isEmpty() || CacheRoot.isEmpty())
    {
        SetError("Android private storage locations are unavailable.");
        SetStatus(ApplicationStatus::Failed);
        return;
    }
    const QByteArray ConfigBytes = QDir::toNativeSeparators(ConfigRoot).toUtf8();
    const QByteArray DataBytes = QDir::toNativeSeparators(DataRoot).toUtf8();
    const QByteArray CacheBytes = QDir::toNativeSeparators(CacheRoot).toUtf8();
    qputenv("WRYDEN_ANDROID_CONFIG", ConfigBytes);
    qputenv("WRYDEN_ANDROID_FILES", DataBytes);
    qputenv("WRYDEN_ANDROID_CACHE", CacheBytes);
#endif

    const DataDirectoryResult Resolved = GetDataDirectory();
    if (!Resolved.Succeeded)
    {
        SetError(Resolved.Error);
        SetStatus(ApplicationStatus::Failed);
        return;
    }
    DataDirectory Storage(
        Resolved.ConfigPath.empty() ? Resolved.Path / "config/wryden" : Resolved.ConfigPath,
        Resolved.DataPath.empty() ? Resolved.Path / "data/wryden" : Resolved.DataPath,
        Resolved.CachePath.empty() ? Resolved.Path / "cache/wryden" : Resolved.CachePath);
    Application = std::make_unique<WrydenApplication>(
        std::move(Storage), "http://127.0.0.1:8080");
    std::string Error;
    if (!Application->Initialize(Error))
    {
        SetError(Error);
        SetStatus(ApplicationStatus::Failed);
        return;
    }
    SetStatus(ApplicationStatus::Ready);
    refresh();
}

WrydenEditorBridge::~WrydenEditorBridge()
{
    if (Application)
    {
        cancelGeneration();
        Application->Shutdown();
    }
}

QString WrydenEditorBridge::Status() const
{
    std::lock_guard<std::mutex> Lock(StateMutex);
    return StatusValue;
}

QString WrydenEditorBridge::CurrentChat() const
{
    return Application ? QString::fromStdString(Application->GetActiveChatId()) : QString();
}

QString WrydenEditorBridge::Error() const
{
    std::lock_guard<std::mutex> Lock(StateMutex);
    return ErrorValue;
}

QVariantList WrydenEditorBridge::Conversations() const
{
    QVariantList Items;
    if (!Application)
    {
        return Items;
    }
    std::string Error;
    for (const ChatSummary& Chat : Application->ListChats(Error))
    {
        QVariantMap Item;
        Item["id"] = QString::fromStdString(Chat.Id);
        Item["title"] = QString::fromStdString(Chat.FirstMessage);
        Item["updated"] = QString::fromStdString(Chat.Date);
        Items.push_back(Item);
    }
    return Items;
}

QVariantList WrydenEditorBridge::Messages() const
{
    std::lock_guard<std::mutex> Lock(StateMutex);
    return MessagesValue;
}

QVariantList WrydenEditorBridge::Memories() const
{
    QVariantList Items;
    if (!Application)
    {
        return Items;
    }
    std::string Error;
    for (const MemoryEntry& Memory : Application->ListMemories(Error))
    {
        QVariantMap Item;
        Item["id"] = QString::fromStdString(Memory.Id);
        Item["text"] = QString::fromStdString(Memory.Text);
        Item["category"] = QString::fromStdString(Memory.Category);
        Items.push_back(Item);
    }
    return Items;
}

QVariantList WrydenEditorBridge::Projects() const
{
    QVariantList Items;
    if (!Application)
    {
        return Items;
    }
    std::string Error;
    for (const ProjectEntry& Project : Application->ListProjects(Error))
    {
        QVariantMap Item;
        Item["id"] = QString::fromStdString(Project.Id);
        Item["name"] = QString::fromStdString(Project.Name);
        Item["description"] = QString::fromStdString(Project.Description);
        Items.push_back(Item);
    }
    return Items;
}

QVariantList WrydenEditorBridge::Tools() const
{
    QVariantList Items;
    if (!Application)
    {
        return Items;
    }
    for (const ToolDefinition& Tool : Application->ListTools())
    {
        QVariantMap Item;
        Item["name"] = QString::fromStdString(Tool.Name);
        Item["description"] = QString::fromStdString(Tool.Description);
        Items.push_back(Item);
    }
    return Items;
}

QVariantList WrydenEditorBridge::Skills() const
{
    QVariantList Items;
    if (!Application)
    {
        return Items;
    }
    std::string Error;
    for (const SkillMetadata& Skill : Application->DiscoverSkills(Error))
    {
        QVariantMap Item;
        Item["name"] = QString::fromStdString(Skill.Name);
        Item["description"] = QString::fromStdString(Skill.Description);
        Items.push_back(Item);
    }
    return Items;
}

void WrydenEditorBridge::SetStatus(ApplicationStatus Status)
{
    QString Text;
    switch (Status)
    {
    case ApplicationStatus::Uninitialised: Text = "Uninitialised"; break;
    case ApplicationStatus::Initialising: Text = "Initialising"; break;
    case ApplicationStatus::Ready: Text = "Ready"; break;
    case ApplicationStatus::Generating: Text = "Generating"; break;
    case ApplicationStatus::WaitingForModel: Text = "Waiting for model"; break;
    case ApplicationStatus::AwaitingApproval: Text = "Awaiting approval"; break;
    case ApplicationStatus::Cancelling: Text = "Cancelling"; break;
    case ApplicationStatus::Cancelled: Text = "Cancelled"; break;
    case ApplicationStatus::Failed: Text = "Failed"; break;
    case ApplicationStatus::ShuttingDown: Text = "Shutting down"; break;
    }
    {
        std::lock_guard<std::mutex> Lock(StateMutex);
        StatusValue = Text;
    }
    QMetaObject::invokeMethod(this, [this]() { emit statusChanged(); }, Qt::QueuedConnection);
}

void WrydenEditorBridge::SetError(const std::string& Error)
{
    {
        std::lock_guard<std::mutex> Lock(StateMutex);
        ErrorValue = QString::fromStdString(Error);
    }
    QMetaObject::invokeMethod(this, [this]() { emit errorChanged(); }, Qt::QueuedConnection);
}

void WrydenEditorBridge::newChat()
{
    if (!Application)
    {
        return;
    }
    Application->StartNewChat();
    {
        std::lock_guard<std::mutex> Lock(StateMutex);
        MessagesValue.clear();
    }
    emit historyChanged();
    emit conversationsChanged();
}

bool WrydenEditorBridge::openChat(const QString& Id)
{
    if (!Application)
    {
        return false;
    }
    std::string Error;
    if (!Application->OpenChat(Id.toStdString(), Error))
    {
        SetError(Error);
        return false;
    }
    QVariantList Items;
    for (const ChatMessage& Message : Application->GetHistory())
    {
        QVariantMap Item;
        Item["role"] = Message.Role == MessageRole::User ? "user" : "assistant";
        Item["text"] = QString::fromStdString(Message.Content);
        Items.push_back(Item);
    }
    {
        std::lock_guard<std::mutex> Lock(StateMutex);
        MessagesValue = std::move(Items);
    }
    emit historyChanged();
    return true;
}

bool WrydenEditorBridge::deleteChat(const QString& Id)
{
    if (!Application)
    {
        return false;
    }
    std::string Error;
    const bool Deleted = Application->DeleteChat(Id.toStdString(), Error);
    if (!Deleted)
    {
        SetError(Error);
    }
    emit conversationsChanged();
    return Deleted;
}

void WrydenEditorBridge::sendMessage(const QString& Message)
{
    if (!Application || Message.trimmed().isEmpty())
    {
        return;
    }
    QVariantMap User;
    User["role"] = "user";
    User["text"] = Message;
    {
        std::lock_guard<std::mutex> Lock(StateMutex);
        MessagesValue.push_back(User);
    }
    emit historyChanged();

    Operation = Application->Submit(
        Message.toStdString(),
        [this](std::string_view Token)
        {
            QMetaObject::invokeMethod(this, [this, Text = QString::fromUtf8(
                                               Token.data(), static_cast<qsizetype>(Token.size()))]()
                                      {
                                          std::lock_guard<std::mutex> Lock(StateMutex);
                                          if (MessagesValue.isEmpty())
                                          {
                                              QVariantMap Assistant;
                                              Assistant["role"] = "assistant";
                                              Assistant["text"] = Text;
                                              MessagesValue.push_back(Assistant);
                                          }
                                          else
                                          {
                                              QVariantMap Last = MessagesValue.last().toMap();
                                              if (Last.value("role").toString() == "assistant")
                                              {
                                                  Last["text"] = Last.value("text").toString() + Text;
                                                  MessagesValue[MessagesValue.size() - 1] = Last;
                                              }
                                              else
                                              {
                                                  QVariantMap Assistant;
                                                  Assistant["role"] = "assistant";
                                                  Assistant["text"] = Text;
                                                  MessagesValue.push_back(Assistant);
                                              }
                                          }
                                          QMetaObject::invokeMethod(this, [this]() { emit historyChanged(); },
                                                                    Qt::QueuedConnection);
                                      }, Qt::QueuedConnection);
        },
        [this](AgentProgress Progress)
        {
            if (Progress == AgentProgress::WaitingForModel)
            {
                SetStatus(ApplicationStatus::WaitingForModel);
            }
            else if (Progress == AgentProgress::Responding)
            {
                SetStatus(ApplicationStatus::Generating);
            }
            else if (Progress == AgentProgress::Cancelled)
            {
                SetStatus(ApplicationStatus::Cancelled);
            }
            else if (Progress == AgentProgress::Completed)
            {
                SetStatus(ApplicationStatus::Ready);
                QMetaObject::invokeMethod(this, [this]() { emit conversationsChanged(); },
                                          Qt::QueuedConnection);
            }
            else if (Progress == AgentProgress::Failed)
            {
                SetStatus(ApplicationStatus::Failed);
            }
        });
}

void WrydenEditorBridge::cancelGeneration()
{
    Operation.Cancel();
}

bool WrydenEditorBridge::addMemory(const QString& Text)
{
    if (!Application)
    {
        return false;
    }
    MemoryEntry Memory;
    Memory.Text = Text.toStdString();
    Memory.Category = "General";
    Memory.Source = "Editor";
    std::string Error;
    const bool Added = Application->AddMemory(Memory, Error);
    if (!Added)
    {
        SetError(Error);
    }
    emit memoriesChanged();
    return Added;
}

bool WrydenEditorBridge::deleteMemory(const QString& Id)
{
    if (!Application)
    {
        return false;
    }
    std::string Error;
    const bool Deleted = Application->DeleteMemory(Id.toStdString(), Error);
    if (!Deleted)
    {
        SetError(Error);
    }
    emit memoriesChanged();
    return Deleted;
}

bool WrydenEditorBridge::addProject(const QString& Name)
{
    if (!Application)
    {
        return false;
    }
    ProjectEntry Project;
    Project.Id = "project-" + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    Project.Name = Name.toStdString();
    std::string Error;
    const bool Added = Application->CreateProject(Project, Error);
    if (!Added)
    {
        SetError(Error);
    }
    emit projectsChanged();
    return Added;
}

bool WrydenEditorBridge::deleteProject(const QString& Id)
{
    if (!Application)
    {
        return false;
    }
    std::string Error;
    const bool Deleted = Application->DeleteProject(Id.toStdString(), Error);
    if (!Deleted)
    {
        SetError(Error);
    }
    emit projectsChanged();
    return Deleted;
}

bool WrydenEditorBridge::activateSkill(const QString& Name)
{
    if (!Application)
    {
        return false;
    }
    std::string Instructions;
    std::string Error;
    const bool Activated = Application->ActivateSkill(Name.toStdString(), Instructions, Error);
    if (!Activated)
    {
        SetError(Error);
    }
    emit skillsChanged();
    return Activated;
}

void WrydenEditorBridge::deactivateSkill()
{
    if (Application)
    {
        Application->DeactivateSkill();
    }
    emit skillsChanged();
}

void WrydenEditorBridge::refresh()
{
    emit conversationsChanged();
    emit memoriesChanged();
    emit projectsChanged();
    emit toolsChanged();
    emit skillsChanged();
}

}

#pragma once

#include <PCH/PCH.h>

#include <Agent/Agent.h>

#include <QObject>
#include <QString>
#include <QVariantList>

namespace Wryden
{

class WrydenEditorBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString status READ Status NOTIFY statusChanged)
    Q_PROPERTY(QString currentChat READ CurrentChat NOTIFY historyChanged)
    Q_PROPERTY(QVariantList conversations READ Conversations NOTIFY conversationsChanged)
    Q_PROPERTY(QVariantList messages READ Messages NOTIFY historyChanged)
    Q_PROPERTY(QVariantList memories READ Memories NOTIFY memoriesChanged)
    Q_PROPERTY(QVariantList projects READ Projects NOTIFY projectsChanged)
    Q_PROPERTY(QVariantList tools READ Tools NOTIFY toolsChanged)
    Q_PROPERTY(QVariantList skills READ Skills NOTIFY skillsChanged)
    Q_PROPERTY(QString error READ Error NOTIFY errorChanged)

public:
    explicit WrydenEditorBridge(QObject* Parent = nullptr);
    ~WrydenEditorBridge() override;

    QString Status() const;
    QString CurrentChat() const;
    QVariantList Conversations() const;
    QVariantList Messages() const;
    QVariantList Memories() const;
    QVariantList Projects() const;
    QVariantList Tools() const;
    QVariantList Skills() const;
    QString Error() const;

    Q_INVOKABLE void newChat();
    Q_INVOKABLE bool openChat(const QString& Id);
    Q_INVOKABLE bool deleteChat(const QString& Id);
    Q_INVOKABLE void sendMessage(const QString& Message);
    Q_INVOKABLE void cancelGeneration();
    Q_INVOKABLE bool addMemory(const QString& Text);
    Q_INVOKABLE bool deleteMemory(const QString& Id);
    Q_INVOKABLE bool addProject(const QString& Name);
    Q_INVOKABLE bool deleteProject(const QString& Id);
    Q_INVOKABLE bool activateSkill(const QString& Name);
    Q_INVOKABLE void deactivateSkill();
    Q_INVOKABLE void refresh();

signals:
    void statusChanged();
    void historyChanged();
    void conversationsChanged();
    void memoriesChanged();
    void projectsChanged();
    void toolsChanged();
    void skillsChanged();
    void errorChanged();

private:
    mutable std::mutex StateMutex;
    std::unique_ptr<WrydenApplication> Application;
    ApplicationOperation Operation;
    QString StatusValue = "Uninitialised";
    QString ErrorValue;
    QVariantList MessagesValue;

    void SetStatus(ApplicationStatus Status);
    void SetError(const std::string& Error);
};

}

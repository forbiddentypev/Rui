#include <PCH/PCH.h>

#include <Agent/Agent.h>
#include "../Bridge/WrydenEditorBridge.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

int main(int ArgumentCount, char** Arguments)
{
    QGuiApplication Application(ArgumentCount, Arguments);
    Application.setApplicationName("Wryden");
    Application.setOrganizationName("Artnae");
    Application.setOrganizationDomain("artnae.com");

    Wryden::WrydenEditorBridge Bridge;
    QQmlApplicationEngine Engine;
    Engine.rootContext()->setContextProperty("Wryden", &Bridge);
    Engine.load(QUrl("qrc:/Qml/Main.qml"));
    if (Engine.rootObjects().isEmpty())
    {
        return 1;
    }
    return Application.exec();
}

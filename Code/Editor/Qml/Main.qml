import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "qrc:/Qml"

ApplicationWindow {
    id: root
    width: 1380
    height: 820
    visible: true
    title: "Wryden"
    color: Theme.background

    readonly property bool mobile: width < 760
    property string page: "Conversations"
    property bool drawerOpen: false

    Drawer {
        id: navigationDrawer
        width: mobile ? Math.min(root.width * 0.82, 320) : Theme.sidebarWidth
        height: root.height
        modal: mobile
        interactive: mobile
        leftPadding: 0
        rightPadding: 0
        onClosed: drawerOpen = false
        onOpened: drawerOpen = true

        background: Rectangle {
            color: Theme.sidebar
            border.color: Theme.border
            border.width: 0
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: "Wryden"
                    color: Theme.text
                    font.family: "Serif"
                    font.pixelSize: 22
                }
                Item { Layout.fillWidth: true }
                ToolButton {
                    visible: mobile
                    text: "×"
                    onClicked: navigationDrawer.close()
                }
            }

            TextField {
                Layout.fillWidth: true
                placeholderText: "Search"
                color: Theme.text
                background: Rectangle {
                    radius: 12
                    color: Theme.surface
                    border.color: Theme.border
                }
            }

            Repeater {
                model: ["Conversations", "Projects", "Memory", "Tools", "Skills", "Settings"]
                delegate: ItemDelegate {
                    Layout.fillWidth: true
                    text: modelData
                    highlighted: page === modelData
                    onClicked: {
                        page = modelData
                        if (mobile)
                            navigationDrawer.close()
                    }
                    contentItem: Text {
                        text: modelData
                        color: page === modelData ? Theme.accentBright : Theme.secondaryText
                        font.pixelSize: 15
                    }
                    background: Rectangle {
                        radius: 10
                        color: page === modelData ? Theme.surfaceRaised : "transparent"
                    }
                }
            }

            Text {
                Layout.topMargin: 20
                text: "Recents"
                color: Theme.secondaryText
                font.pixelSize: 12
            }

            Repeater {
                model: Wryden.conversations
                delegate: ItemDelegate {
                    Layout.fillWidth: true
                    onClicked: {
                        Wryden.openChat(modelData.id)
                        page = "Conversations"
                        if (mobile)
                            navigationDrawer.close()
                    }
                    contentItem: Column {
                        spacing: 3
                        Text {
                            width: parent.width
                            text: modelData.title || "Untitled conversation"
                            color: Theme.text
                            elide: Text.ElideRight
                            font.pixelSize: 13
                        }
                        Text {
                            text: modelData.updated
                            color: Theme.secondaryText
                            font.pixelSize: 11
                        }
                    }
                    background: Rectangle {
                        radius: 8
                        color: "transparent"
                    }
                }
            }

            Item { Layout.fillHeight: true }

            Button {
                Layout.fillWidth: true
                text: "+  New chat"
                onClicked: {
                    Wryden.newChat()
                    page = "Conversations"
                    if (mobile)
                        navigationDrawer.close()
                }
                contentItem: Text {
                    text: parent.text
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.text
                }
                background: Rectangle {
                    radius: 12
                    color: Theme.accent
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: mobile ? 0 : Theme.sidebarWidth
        color: Theme.background

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: mobile ? 72 : 64
                color: Theme.background
                border.color: Theme.border
                border.width: 0

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: mobile ? 16 : 24
                    anchors.rightMargin: mobile ? 16 : 24

                    ToolButton {
                        text: "☰"
                        onClicked: {
                            if (mobile)
                                navigationDrawer.open()
                            else
                                drawerOpen ? navigationDrawer.close() : navigationDrawer.open()
                        }
                    }

                    Item { Layout.fillWidth: true }
                    Text {
                        visible: mobile
                        text: "Wryden"
                        color: Theme.text
                        font.family: "Serif"
                        font.pixelSize: 22
                    }
                    Item { Layout.fillWidth: true }

                    ToolButton {
                        text: "◎"
                        onClicked: page = "Settings"
                    }
                }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: ["Conversations", "Projects", "Memory", "Tools", "Skills", "Settings"].indexOf(page)

                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            Column {
                                visible: Wryden.messages.length === 0
                                anchors.centerIn: parent
                                spacing: 14
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "✦"
                                    color: Theme.accentBright
                                    font.pixelSize: mobile ? 72 : 96
                                }
                                Text {
                                    text: "What shall we work on?"
                                    color: Theme.text
                                    font.family: "Serif"
                                    font.pixelSize: mobile ? 30 : 42
                                    horizontalAlignment: Text.AlignHCenter
                                    width: root.width - (mobile ? 32 : 180)
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "Your AI workspace, powered by Wryden."
                                    color: Theme.secondaryText
                                    font.pixelSize: mobile ? 14 : 15
                                }
                            }

                            ListView {
                                visible: Wryden.messages.length > 0
                                anchors.fill: parent
                                anchors.margins: mobile ? 16 : 40
                                spacing: 18
                                clip: true
                                model: Wryden.messages
                                delegate: Column {
                                    width: ListView.view.width
                                    spacing: 6
                                    Text {
                                        text: modelData.role === "user" ? "You" : "Wryden"
                                        color: modelData.role === "user" ? Theme.accentBright : Theme.secondaryText
                                        font.bold: true
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        width: parent.width
                                        text: modelData.text
                                        wrapMode: Text.Wrap
                                        color: Theme.text
                                        font.pixelSize: 16
                                        lineHeight: 1.35
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.fillWidth: true
                            Layout.maximumWidth: mobile ? root.width - 32 : 640
                            Layout.preferredHeight: mobile ? 58 : 116
                            Layout.bottomMargin: mobile ? 10 : 18
                            Layout.leftMargin: mobile ? 16 : 20
                            Layout.rightMargin: mobile ? 16 : 20
                            radius: Theme.radius
                            color: Theme.surface
                            border.color: Theme.border

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 8

                                TextField {
                                    id: composer
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    placeholderText: "Message Wryden..."
                                    color: Theme.text
                                    selectedTextColor: Theme.background
                                    selectionColor: Theme.accentBright
                                    Keys.onReturnPressed: function(event) {
                                        if (!event.modifiers || event.modifiers === Qt.NoModifier) {
                                            if (text.trim().length > 0) {
                                                Wryden.sendMessage(text)
                                                text = ""
                                            }
                                            event.accepted = true
                                        }
                                    }
                                    background: Rectangle {
                                        color: "transparent"
                                    }
                                }

                                ToolButton {
                                    text: "＋"
                                    enabled: false
                                    opacity: 0.45
                                }
                                ToolButton {
                                    text: "↑"
                                    enabled: composer.text.trim().length > 0
                                    onClicked: {
                                        Wryden.sendMessage(composer.text)
                                        composer.text = ""
                                    }
                                    background: Rectangle {
                                        radius: 10
                                        color: parent.enabled ? Theme.accent : Theme.surfaceRaised
                                    }
                                }
                            }
                        }
                    }
                }

                ListView {
                    anchors.fill: parent
                    anchors.margins: 32
                    model: Wryden.projects
                    delegate: Rectangle {
                        width: ListView.view.width
                        height: 72
                        radius: 12
                        color: Theme.surface
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 18
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.name
                            color: Theme.text
                        }
                    }
                }

                ListView {
                    anchors.fill: parent
                    anchors.margins: 32
                    model: Wryden.memories
                    delegate: Rectangle {
                        width: ListView.view.width
                        height: 72
                        radius: 12
                        color: Theme.surface
                        Text {
                            anchors.fill: parent
                            anchors.margins: 18
                            text: modelData.text
                            color: Theme.text
                            elide: Text.ElideRight
                        }
                    }
                }

                ListView {
                    anchors.fill: parent
                    anchors.margins: 32
                    model: Wryden.tools
                    delegate: Rectangle {
                        width: ListView.view.width
                        height: 72
                        radius: 12
                        color: Theme.surface
                        Text {
                            anchors.fill: parent
                            anchors.margins: 18
                            text: modelData.name + " — " + modelData.description
                            color: Theme.text
                        }
                    }
                }

                ListView {
                    anchors.fill: parent
                    anchors.margins: 32
                    model: Wryden.skills
                    delegate: Rectangle {
                        width: ListView.view.width
                        height: 72
                        radius: 12
                        color: Theme.surface
                        Text {
                            anchors.fill: parent
                            anchors.margins: 18
                            text: modelData.name + " — " + modelData.description
                            color: Theme.text
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: Wryden.activateSkill(modelData.name)
                        }
                    }
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 32
                    spacing: 12
                    Text {
                        text: "Settings"
                        color: Theme.text
                        font.pixelSize: 24
                    }
                    Text {
                        text: "Status: " + Wryden.status
                        color: Theme.secondaryText
                    }
                    Text {
                        visible: Wryden.error.length > 0
                        text: Wryden.error
                        color: "#e7a9a9"
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        if (mobile)
            navigationDrawer.close()
        else
            navigationDrawer.open()
    }
}

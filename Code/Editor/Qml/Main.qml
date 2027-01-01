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
    property bool desktopSidebarOpen: true
    property bool searchOpen: false
    property string composerText: ""

    function submitComposer() {
        if (composerText.trim().length === 0)
            return
        Wryden.sendMessage(composerText)
        composerText = ""
    }

    component RowIcon: Image {
        width: 18
        height: 18
        fillMode: Image.PreserveAspectFit
        sourceSize.width: 18
        sourceSize.height: 18
    }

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
            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                width: 1
                color: Theme.border
                visible: !mobile
            }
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
                    font.family: "Georgia"
                    font.pixelSize: 22
                }
                Item { Layout.fillWidth: true }
                ToolButton {
                    visible: !mobile
                    onClicked: searchOpen = !searchOpen
                    contentItem: RowIcon {
                        anchors.centerIn: parent
                        source: "qrc:/Resources/Search.svg"
                    }
                }
                ToolButton {
                    visible: mobile
                    text: "×"
                    onClicked: navigationDrawer.close()
                }
            }

            TextField {
                Layout.fillWidth: true
                visible: mobile || searchOpen
                placeholderText: "Search"
                color: Theme.text
                leftPadding: 38
                RowIcon {
                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    source: "qrc:/Resources/Search.svg"
                }
                background: Rectangle {
                    radius: 8
                    color: Theme.surface
                    border.color: Theme.border
                }
            }

            Repeater {
                model: [
                    {name: "Conversations", icon: "qrc:/Resources/Chat.svg"},
                    {name: "Projects", icon: "qrc:/Resources/Project.svg"},
                    {name: "Memory", icon: "qrc:/Resources/Memory.svg"},
                    {name: "Tools", icon: "qrc:/Resources/Tools.svg"},
                    {name: "Skills", icon: "qrc:/Resources/Skills.svg"}
                ]
                delegate: ItemDelegate {
                    Layout.fillWidth: true
                    text: modelData.name
                    highlighted: page === modelData.name
                    onClicked: {
                        page = modelData.name
                        if (mobile)
                            navigationDrawer.close()
                    }
                    contentItem: RowLayout {
                        spacing: 10
                        RowIcon {
                            source: modelData.icon
                        }
                        Text {
                            text: modelData.name
                            color: page === modelData.name ? Theme.text : Theme.secondaryText
                            font.pixelSize: 15
                        }
                    }
                    background: Rectangle {
                        radius: 10
                        color: page === modelData.name ? Theme.surfaceRaised : "transparent"
                    }
                }
            }

            Text {
                Layout.topMargin: 20
                text: "Recents"
                color: Theme.secondaryText
                font.pixelSize: 12
            }

            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: 180
                Layout.minimumHeight: 72
                clip: true
                spacing: 2
                model: Wryden.conversations
                delegate: ItemDelegate {
                    width: ListView.view.width
                    height: 46
                    highlighted: modelData.id === Wryden.currentChat
                    onClicked: {
                        if (Wryden.openChat(modelData.id)) {
                            page = "Conversations"
                            if (mobile)
                                navigationDrawer.close()
                        }
                    }
                    contentItem: Column {
                        anchors.verticalCenter: parent.verticalCenter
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
                        radius: 6
                        color: parent.hovered || parent.highlighted
                               ? Theme.surfaceRaised : "transparent"
                        Behavior on color {
                            ColorAnimation { duration: Theme.transitionDuration }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                Layout.bottomMargin: 12
                color: Theme.border
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                ToolButton {
                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 34
                    onClicked: page = "Settings"
                    contentItem: Text {
                        text: "W"
                        color: Theme.secondaryText
                        font.family: "Georgia"
                        font.pixelSize: 16
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: width / 2
                        color: Theme.surface
                        border.color: Theme.border
                    }
                }

                Item { Layout.fillWidth: true }

                Button {
                    Layout.preferredWidth: 116
                    Layout.preferredHeight: 32
                    onClicked: {
                        Wryden.newChat()
                        page = "Conversations"
                        if (mobile)
                            navigationDrawer.close()
                    }
                    contentItem: RowLayout {
                        spacing: 7
                        RowIcon {
                            source: "qrc:/Resources/Plus.svg"
                        }
                        Text {
                            text: "New chat"
                            color: Theme.text
                            font.pixelSize: 13
                            Layout.fillWidth: true
                        }
                    }
                    background: Rectangle {
                        radius: 9
                        color: parent.hovered ? Theme.surfaceHover : Theme.surfaceRaised
                        border.color: parent.hovered ? "#3a3a3a" : Theme.border
                        Behavior on color {
                            ColorAnimation { duration: Theme.transitionDuration }
                        }
                        Behavior on border.color {
                            ColorAnimation { duration: Theme.transitionDuration }
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: mobile ? 0 : (desktopSidebarOpen ? Theme.sidebarWidth : 0)
        Behavior on anchors.leftMargin {
            NumberAnimation {
                duration: 240
                easing.type: Easing.InOutCubic
            }
        }
        color: Theme.background

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: mobile ? 108 : 64
                color: Theme.background
                border.color: Theme.border
                border.width: 0

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    RowLayout {
                        visible: mobile
                        Layout.fillWidth: true
                        Layout.preferredHeight: 44
                        Layout.leftMargin: 24
                        Layout.rightMargin: 24
                        Text {
                            text: "01:45"
                            color: Theme.text
                            font.pixelSize: 16
                            font.bold: true
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: "▂▅▇  ◉  ▰"
                            color: Theme.text
                            font.pixelSize: 12
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.leftMargin: mobile ? 16 : 24
                        Layout.rightMargin: mobile ? 16 : 24

                        ToolButton {
                            contentItem: RowIcon {
                                anchors.centerIn: parent
                                source: "qrc:/Resources/Menu.svg"
                            }
                            onClicked: {
                                if (mobile)
                                    navigationDrawer.open()
                                else {
                                    desktopSidebarOpen = !desktopSidebarOpen
                                    if (desktopSidebarOpen)
                                        navigationDrawer.open()
                                    else
                                        navigationDrawer.close()
                                }
                            }
                        }

                        Item { Layout.fillWidth: true }
                        Text {
                            visible: mobile
                            text: "Wryden"
                            color: Theme.text
                            font.family: "Georgia"
                            font.pixelSize: 28
                        }
                        Item { Layout.fillWidth: true }

                        ToolButton {
                            onClicked: page = "Settings"
                            contentItem: RowIcon {
                                anchors.centerIn: parent
                                source: "qrc:/Resources/User.svg"
                            }
                            background: Rectangle {
                                radius: width / 2
                                color: Theme.surface
                                border.color: Theme.border
                            }
                        }
                    }
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: Theme.border
                visible: !mobile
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
                                spacing: 12
                                Item {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: mobile ? 136 : 144
                                    height: mobile ? 136 : 144
                                    Image {
                                        id: logoGlow
                                        anchors.centerIn: parent
                                        width: mobile ? 172 : 184
                                        height: mobile ? 172 : 184
                                        source: "qrc:/Resources/WrydenGlow.svg"
                                        fillMode: Image.PreserveAspectFit
                                        smooth: true
                                        SequentialAnimation {
                                            running: true
                                            loops: Animation.Infinite
                                            NumberAnimation {
                                                target: logoGlow
                                                property: "opacity"
                                                from: 0.82
                                                to: 1.0
                                                duration: 1900
                                                easing.type: Easing.InOutSine
                                            }
                                            NumberAnimation {
                                                target: logoGlow
                                                property: "opacity"
                                                from: 1.0
                                                to: 0.82
                                                duration: 1900
                                                easing.type: Easing.InOutSine
                                            }
                                        }
                                    }
                                    Image {
                                        anchors.centerIn: parent
                                        width: mobile ? 120 : 126
                                        height: mobile ? 120 : 126
                                        source: "qrc:/Resources/WrydenEmblem.png"
                                        sourceSize.width: 154
                                        sourceSize.height: 154
                                        fillMode: Image.PreserveAspectFit
                                        smooth: true
                                        mipmap: true
                                    }
                                }
                                Text {
                                    text: "What shall we work on?"
                                    color: Theme.text
                                    font.family: "Georgia"
                                    font.pixelSize: mobile ? 34 : 42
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
                            Layout.preferredHeight: mobile ? 58 : 124
                            Layout.bottomMargin: mobile ? 10 : 18
                            Layout.leftMargin: mobile ? 16 : 20
                            Layout.rightMargin: mobile ? 16 : 20
                            radius: Theme.radius
                            color: Theme.surface
                            border.color: Theme.border

                            RowLayout {
                                visible: mobile
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 8

                                ToolButton {
                                    Layout.preferredWidth: 36
                                    Layout.preferredHeight: 36
                                    enabled: false
                                    opacity: 0.75
                                    contentItem: RowIcon {
                                        anchors.centerIn: parent
                                        source: "qrc:/Resources/Plus.svg"
                                    }
                                    background: Rectangle {
                                        radius: 18
                                        color: "transparent"
                                    }
                                }

                                TextField {
                                    id: mobileComposer
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    text: root.composerText
                                    onTextChanged: {
                                        if (root.composerText !== text)
                                            root.composerText = text
                                    }
                                    placeholderText: "Message Wryden..."
                                    color: Theme.text
                                    selectedTextColor: Theme.background
                                    selectionColor: Theme.accentBright
                                    Keys.onReturnPressed: function(event) {
                                        root.submitComposer()
                                        event.accepted = true
                                    }
                                    background: Rectangle {
                                        color: "transparent"
                                    }
                                }

                                ToolButton {
                                    Layout.preferredWidth: 36
                                    Layout.preferredHeight: 36
                                    enabled: false
                                    opacity: 0.45
                                    contentItem: RowIcon {
                                        anchors.centerIn: parent
                                        source: "qrc:/Resources/Mic.svg"
                                    }
                                }
                                ToolButton {
                                    Layout.preferredWidth: 36
                                    Layout.preferredHeight: 36
                                    enabled: root.composerText.trim().length > 0
                                    onClicked: root.submitComposer()
                                    contentItem: RowIcon {
                                        anchors.centerIn: parent
                                        source: "qrc:/Resources/Send.svg"
                                    }
                                    background: Rectangle {
                                        radius: 10
                                        color: parent.enabled ? Theme.accent : Theme.surfaceRaised
                                    }
                                }
                            }

                            ColumnLayout {
                                visible: !mobile
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 4

                                TextArea {
                                    id: desktopComposer
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    text: root.composerText
                                    onTextChanged: {
                                        if (root.composerText !== text)
                                            root.composerText = text
                                    }
                                    placeholderText: "Message Wryden..."
                                    color: Theme.text
                                    selectedTextColor: Theme.background
                                    selectionColor: Theme.accentBright
                                    wrapMode: TextEdit.Wrap
                                    font.italic: true
                                    font.pixelSize: 15
                                    Keys.onPressed: function(event) {
                                        if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                                                && (event.modifiers & Qt.ControlModifier)) {
                                            root.submitComposer()
                                            event.accepted = true
                                        }
                                    }
                                    background: Rectangle {
                                        color: "transparent"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 36
                                    spacing: 8

                                    ToolButton {
                                        Layout.preferredWidth: 34
                                        Layout.preferredHeight: 34
                                        enabled: false
                                        contentItem: RowIcon {
                                            anchors.centerIn: parent
                                            source: "qrc:/Resources/Plus.svg"
                                        }
                                        background: Rectangle {
                                            radius: 8
                                            color: Theme.surfaceRaised
                                            border.color: Theme.border
                                        }
                                    }

                                    Item { Layout.fillWidth: true }

                                    ToolButton {
                                        Layout.preferredWidth: 34
                                        Layout.preferredHeight: 34
                                        enabled: false
                                        contentItem: RowIcon {
                                            anchors.centerIn: parent
                                            source: "qrc:/Resources/Mic.svg"
                                        }
                                        background: Rectangle {
                                            radius: 8
                                            color: Theme.surfaceRaised
                                            border.color: Theme.border
                                        }
                                    }

                                    ToolButton {
                                        Layout.preferredWidth: 34
                                        Layout.preferredHeight: 34
                                        enabled: root.composerText.trim().length > 0
                                        onClicked: root.submitComposer()
                                        contentItem: RowIcon {
                                            anchors.centerIn: parent
                                            source: "qrc:/Resources/Send.svg"
                                        }
                                        background: Rectangle {
                                            radius: 8
                                            color: parent.enabled ? Theme.accent : Theme.surfaceRaised
                                            Behavior on color {
                                                ColorAnimation { duration: Theme.transitionDuration }
                                            }
                                        }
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

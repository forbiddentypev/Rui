import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "qrc:/Qml"

ApplicationWindow {
    id: root
    width: 1380
    height: 760
    minimumWidth: 360
    minimumHeight: 560
    visible: true
    title: "Wryden"
    color: Theme.background

    readonly property bool mobile: width < 760
    readonly property bool isGenerating: Wryden.status === "Generating"
                                         || Wryden.status === "Waiting for model"
    readonly property var pages: ["Conversations", "Projects", "Memory", "Tools", "Skills", "Settings"]
    property string page: "Conversations"
    property bool desktopSidebarOpen: true
    property bool searchOpen: false
    property string searchQuery: ""
    property string composerText: ""
    property bool entered: false

    readonly property var filteredConversations: {
        const list = Wryden.conversations || []
        const q = searchQuery.trim().toLowerCase()
        if (q.length === 0)
            return list
        const out = []
        for (let i = 0; i < list.length; ++i) {
            const item = list[i]
            const title = (item.title || "").toLowerCase()
            const updated = (item.updated || "").toLowerCase()
            if (title.indexOf(q) !== -1 || updated.indexOf(q) !== -1)
                out.push(item)
        }
        return out
    }

    function submitComposer() {
        if (isGenerating) {
            Wryden.cancelGeneration()
            return
        }
        const trimmed = composerText.trim()
        if (trimmed.length === 0)
            return
        Wryden.sendMessage(trimmed)
        composerText = ""
    }

    function switchPage(target) {
        if (page === target) {
            if (mobile)
                mobileDrawer.close()
            return
        }
        page = target
        if (mobile)
            mobileDrawer.close()
    }

    function toggleSidebar() {
        if (mobile) {
            if (mobileDrawer.opened)
                mobileDrawer.close()
            else
                mobileDrawer.open()
        } else {
            desktopSidebarOpen = !desktopSidebarOpen
        }
    }

    function formatRelativeDate(value) {
        if (!value || value.length === 0)
            return ""
        return value
    }

    onMobileChanged: {
        if (!mobile && mobileDrawer.opened)
            mobileDrawer.close()
    }

    Component.onCompleted: {
        entranceTimer.start()
    }

    Timer {
        id: entranceTimer
        interval: 16
        onTriggered: root.entered = true
    }

    // Reusable vector icon
    component VectorIcon: Image {
        property int size: 17
        width: size
        height: size
        sourceSize.width: size * 2
        sourceSize.height: size * 2
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
    }

    // Subtle circular/square icon button with smooth hover & press scale
    component ChromeIconButton: AbstractButton {
        id: btn
        property string iconSource: ""
        property int iconSize: 18
        property color bgColor: "transparent"
        property color bgHoverColor: Theme.surfaceRaised
        property color strokeColor: "transparent"
        property color strokeHoverColor: Theme.border
        property int cornerRadius: 8

        implicitWidth: 34
        implicitHeight: 34
        hoverEnabled: true

        scale: btn.pressed ? 0.93 : 1.0
        Behavior on scale {
            NumberAnimation { duration: Theme.durationFast; easing.type: Easing.OutCubic }
        }

        background: Rectangle {
            radius: btn.cornerRadius
            color: btn.hovered || btn.down ? btn.bgHoverColor : btn.bgColor
            border.width: 1
            border.color: btn.hovered || btn.down ? btn.strokeHoverColor : btn.strokeColor
            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
            Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }
        }

        contentItem: Item {
            VectorIcon {
                anchors.centerIn: parent
                size: btn.iconSize
                source: btn.iconSource
                opacity: btn.enabled ? (btn.hovered ? 1.0 : 0.88) : 0.45
                Behavior on opacity { NumberAnimation { duration: Theme.durationFast } }
            }
        }
    }

    // Shared sidebar content used by both desktop panel and mobile drawer
    component SidebarContent: Rectangle {
        id: sidebarRoot
        property bool inDrawer: false
        color: Theme.sidebar

        // Right edge hairline divider (desktop)
        Rectangle {
            visible: !sidebarRoot.inDrawer
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            width: 1
            color: Theme.border
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Top brand row — matches workspace header height so dividers align cleanly
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: Theme.headerHeight

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 14
                    spacing: 8

                    Text {
                        text: "Wryden"
                        color: Theme.text
                        font.family: Theme.serifFont
                        font.pixelSize: 21
                        font.letterSpacing: 0.2
                    }

                    Item { Layout.fillWidth: true }

                    ChromeIconButton {
                        visible: !sidebarRoot.inDrawer
                        iconSource: "qrc:/Resources/Search.svg"
                        iconSize: 17
                        cornerRadius: 17
                        bgHoverColor: Theme.surfaceRaised
                        strokeHoverColor: Theme.borderSubtle
                        onClicked: {
                            root.searchOpen = !root.searchOpen
                            if (root.searchOpen)
                                sidebarSearchField.forceActiveFocus()
                            else
                                root.searchQuery = ""
                        }
                    }

                    ChromeIconButton {
                        visible: sidebarRoot.inDrawer
                        iconSource: "qrc:/Resources/Close.svg"
                        iconSize: 17
                        cornerRadius: 17
                        onClicked: mobileDrawer.close()
                    }
                }

                // Bottom divider continuous with the workspace top bar
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: Theme.border
                }
            }

            // Collapsible search field (always shown in mobile drawer, toggled on desktop)
            Item {
                Layout.fillWidth: true
                readonly property bool shown: sidebarRoot.inDrawer || root.searchOpen
                Layout.preferredHeight: shown ? 52 : 0
                opacity: shown ? 1.0 : 0.0
                clip: true

                Behavior on Layout.preferredHeight {
                    NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic }
                }
                Behavior on opacity {
                    NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic }
                }

                TextField {
                    id: sidebarSearchField
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    height: 36
                    text: root.searchQuery
                    onTextChanged: {
                        if (root.searchQuery !== text)
                            root.searchQuery = text
                    }
                    placeholderText: "Search conversations..."
                    placeholderTextColor: Theme.mutedText
                    color: Theme.text
                    selectedTextColor: Theme.background
                    selectionColor: Theme.accentBright
                    font.family: Theme.sansFont
                    font.pixelSize: 13
                    leftPadding: 34
                    rightPadding: 12

                    VectorIcon {
                        anchors.left: parent.left
                        anchors.leftMargin: 11
                        anchors.verticalCenter: parent.verticalCenter
                        size: 14
                        source: "qrc:/Resources/Search.svg"
                        opacity: 0.72
                    }

                    background: Rectangle {
                        radius: 9
                        color: Theme.surface
                        border.width: 1
                        border.color: sidebarSearchField.activeFocus ? Theme.accentBorder : Theme.border
                        Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }
                    }
                }
            }

            // Primary navigation
            ColumnLayout {
                Layout.fillWidth: true
                Layout.topMargin: 14
                Layout.leftMargin: 10
                Layout.rightMargin: 10
                spacing: 3

                Repeater {
                    model: [
                        { name: "Conversations", icon: "qrc:/Resources/Chat.svg" },
                        { name: "Projects",      icon: "qrc:/Resources/Project.svg" },
                        { name: "Memory",        icon: "qrc:/Resources/Memory.svg" },
                        { name: "Tools",         icon: "qrc:/Resources/Tools.svg" },
                        { name: "Skills",        icon: "qrc:/Resources/Skills.svg" }
                    ]

                    delegate: AbstractButton {
                        id: navItem
                        required property var modelData
                        readonly property bool active: root.page === modelData.name

                        Layout.fillWidth: true
                        Layout.preferredHeight: 39
                        hoverEnabled: true
                        onClicked: root.switchPage(modelData.name)

                        background: Rectangle {
                            radius: 9
                            color: navItem.active
                                   ? Theme.surfaceActive
                                   : (navItem.hovered ? Theme.surfaceSoft : "transparent")
                            border.width: 1
                            border.color: navItem.active ? Theme.borderSubtle : "transparent"
                            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                            Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }

                            // Subtle emerald active accent strip on the left
                            Rectangle {
                                anchors.left: parent.left
                                anchors.leftMargin: 0
                                anchors.verticalCenter: parent.verticalCenter
                                width: 2
                                height: navItem.active ? 14 : 0
                                radius: 1
                                color: Theme.accentBright
                                opacity: navItem.active ? 0.55 : 0.0
                                Behavior on height {
                                    NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic }
                                }
                                Behavior on opacity {
                                    NumberAnimation { duration: Theme.durationFast }
                                }
                            }
                        }

                        contentItem: RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 12

                            VectorIcon {
                                size: 17
                                source: navItem.modelData.icon
                                opacity: navItem.active ? 1.0 : (navItem.hovered ? 0.92 : 0.72)
                                Behavior on opacity { NumberAnimation { duration: Theme.durationFast } }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: navItem.modelData.name
                                color: navItem.active ? Theme.text : (navItem.hovered ? Theme.text : Theme.secondaryText)
                                font.family: Theme.sansFont
                                font.pixelSize: 14
                                font.weight: navItem.active ? Font.Medium : Font.Normal
                                Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                            }
                        }
                    }
                }
            }

            // Recents section divider & label
            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 16
                Layout.leftMargin: 18
                Layout.rightMargin: 18
                Layout.preferredHeight: 1
                color: Theme.borderSubtle
            }

            Text {
                Layout.topMargin: 14
                Layout.leftMargin: 20
                Layout.bottomMargin: 8
                text: "Recents"
                color: Theme.mutedText
                font.family: Theme.sansFont
                font.pixelSize: 12
                font.weight: Font.Medium
                font.letterSpacing: 0.2
            }

            // Scrollable Recents list — title on left, timestamp right-aligned on same row
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 10
                Layout.rightMargin: 10

                ListView {
                    id: recentsList
                    anchors.fill: parent
                    clip: true
                    spacing: 2
                    boundsBehavior: Flickable.StopAtBounds
                    model: root.filteredConversations

                    ScrollBar.vertical: ScrollBar {
                        policy: ScrollBar.AsNeeded
                        visible: recentsList.contentHeight > recentsList.height
                        contentItem: Rectangle {
                            implicitWidth: 4
                            radius: 2
                            color: Theme.borderStrong
                            opacity: 0.65
                        }
                    }

                    delegate: AbstractButton {
                        id: chatRow
                        required property var modelData
                        readonly property bool isCurrent: modelData.id === Wryden.currentChat
                                                          && root.page === "Conversations"

                        width: ListView.view.width
                        height: 36
                        hoverEnabled: true

                        onClicked: {
                            if (Wryden.openChat(modelData.id)) {
                                root.switchPage("Conversations")
                            }
                        }

                        background: Rectangle {
                            radius: 8
                            color: chatRow.isCurrent
                                   ? Theme.surfaceRaised
                                   : (chatRow.hovered ? Theme.surfaceSoft : "transparent")
                            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                        }

                        contentItem: RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 10

                            Text {
                                Layout.fillWidth: true
                                text: chatRow.modelData.title || "Untitled conversation"
                                color: chatRow.isCurrent || chatRow.hovered ? Theme.text : "#cfd6d3"
                                font.family: Theme.sansFont
                                font.pixelSize: 13
                                font.weight: chatRow.isCurrent ? Font.Medium : Font.Normal
                                elide: Text.ElideRight
                                verticalAlignment: Text.AlignVCenter
                                Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                            }

                            Text {
                                visible: text.length > 0
                                text: root.formatRelativeDate(chatRow.modelData.updated)
                                color: Theme.mutedText
                                font.family: Theme.sansFont
                                font.pixelSize: 11
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                }

                // Subtle empty state when no conversations exist yet
                Text {
                    visible: recentsList.count === 0
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.topMargin: 8
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    text: root.searchQuery.trim().length > 0
                          ? "No matching conversations."
                          : "Your recent chats will appear here."
                    color: Theme.mutedText
                    font.family: Theme.sansFont
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            // Footer hairline divider
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Theme.border
            }

            // Sidebar footer: circular W monogram on left, "+ New chat" pill on right
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 62

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 10

                    AbstractButton {
                        id: monogramBtn
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 32
                        hoverEnabled: true
                        onClicked: root.switchPage("Settings")

                        scale: monogramBtn.pressed ? 0.93 : 1.0
                        Behavior on scale {
                            NumberAnimation { duration: Theme.durationFast; easing.type: Easing.OutCubic }
                        }

                        background: Rectangle {
                            radius: width / 2
                            color: monogramBtn.hovered ? Theme.surfaceRaised : Theme.surfaceSoft
                            border.width: 1
                            border.color: monogramBtn.hovered ? Theme.borderStrong : Theme.border
                            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                            Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }
                        }

                        contentItem: Text {
                            text: "W"
                            color: monogramBtn.hovered ? Theme.text : Theme.secondaryText
                            font.family: Theme.serifFont
                            font.pixelSize: 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    AbstractButton {
                        id: newChatBtn
                        Layout.preferredHeight: 32
                        implicitWidth: newChatContent.implicitWidth + 28
                        padding: 0
                        hoverEnabled: true

                        scale: newChatBtn.pressed ? 0.96 : 1.0
                        Behavior on scale {
                            NumberAnimation { duration: Theme.durationFast; easing.type: Easing.OutCubic }
                        }

                        onClicked: {
                            Wryden.newChat()
                            root.switchPage("Conversations")
                        }

                        background: Rectangle {
                            radius: 8
                            color: newChatBtn.hovered ? Theme.surfaceHover : Theme.surface
                            border.width: 1
                            border.color: newChatBtn.hovered ? Theme.borderStrong : Theme.border
                            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                            Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }
                        }

                        contentItem: Item {
                            Row {
                                id: newChatContent
                                anchors.centerIn: parent
                                spacing: 7

                                VectorIcon {
                                    anchors.verticalCenter: parent.verticalCenter
                                    size: 13
                                    source: "qrc:/Resources/Plus.svg"
                                    opacity: newChatBtn.hovered ? 1.0 : 0.85
                                }

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "New chat"
                                    color: Theme.text
                                    font.family: Theme.sansFont
                                    font.pixelSize: 13
                                    font.weight: Font.Medium
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Mobile modal drawer with smooth scrim
    Drawer {
        id: mobileDrawer
        width: Math.min(root.width * 0.82, 300)
        height: root.height
        edge: Qt.LeftEdge
        modal: true
        interactive: root.mobile
        padding: 0
        background: Item {}

        Overlay.modal: Rectangle {
            color: "#000000"
            opacity: 0.56
        }

        SidebarContent {
            anchors.fill: parent
            inDrawer: true
        }
    }

    // Main horizontal shell: seamless animated desktop sidebar + workspace
    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Desktop sidebar panel (smoothly collapses to width 0)
        Item {
            id: desktopSidebarSlot
            visible: !root.mobile
            Layout.fillHeight: true
            Layout.preferredWidth: root.desktopSidebarOpen ? Theme.sidebarWidth : 0
            clip: true

            Behavior on Layout.preferredWidth {
                NumberAnimation { duration: 260; easing.type: Easing.InOutCubic }
            }

            SidebarContent {
                width: Theme.sidebarWidth
                height: parent.height
                anchors.right: parent.right
                opacity: root.desktopSidebarOpen ? 1.0 : 0.0
                Behavior on opacity {
                    NumberAnimation { duration: 200; easing.type: Easing.OutCubic }
                }
            }
        }

        // Main Workspace container
        Rectangle {
            id: workspace
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.background
            clip: true

            // Very subtle ambient emerald wash behind the hero region (desktop)
            Image {
                visible: !root.mobile && root.page === "Conversations" && Wryden.messages.length === 0
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.verticalCenter: parent.verticalCenter
                anchors.verticalCenterOffset: -44
                width: 680
                height: 680
                source: "qrc:/Resources/WrydenGlow.svg"
                fillMode: Image.PreserveAspectFit
                opacity: root.entered ? 0.34 : 0.0
                Behavior on opacity {
                    NumberAnimation { duration: 700; easing.type: Easing.OutCubic }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Workspace top header bar — divider lives INSIDE this item
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.mobile ? Theme.mobileHeaderHeight : Theme.headerHeight

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: root.mobile ? 16 : 20
                        anchors.rightMargin: root.mobile ? 16 : 20

                        ChromeIconButton {
                            iconSource: "qrc:/Resources/Menu.svg"
                            iconSize: 19
                            cornerRadius: 8
                            onClicked: root.toggleSidebar()
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            visible: root.mobile
                            text: "Wryden"
                            color: Theme.text
                            font.family: Theme.serifFont
                            font.pixelSize: 25
                            font.letterSpacing: 0.2
                        }

                        Item { Layout.fillWidth: true }

                        ChromeIconButton {
                            implicitWidth: 34
                            implicitHeight: 34
                            cornerRadius: 17
                            iconSource: "qrc:/Resources/User.svg"
                            iconSize: 18
                            bgColor: Theme.surfaceSoft
                            bgHoverColor: Theme.surfaceRaised
                            strokeColor: Theme.border
                            strokeHoverColor: Theme.borderStrong
                            onClicked: root.switchPage("Settings")
                        }
                    }

                    // Crisp 1px header bottom divider (desktop only, matches laptop.png)
                    Rectangle {
                        visible: !root.mobile
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 1
                        color: Theme.border
                    }
                }

                // Page Stack with smooth cross-fade + subtle vertical slide transitions
                Item {
                    id: pageViewport
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true

                    // ── Page 0: Conversations (Welcome Hero + Active Chat + Composer) ──
                    Item {
                        id: conversationsPage
                        anchors.fill: parent
                        readonly property bool active: root.page === "Conversations"
                        opacity: active ? 1.0 : 0.0
                        visible: opacity > 0.01
                        transform: Translate {
                            y: conversationsPage.active ? 0 : 12
                            Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                        }
                        Behavior on opacity { NumberAnimation { duration: 210; easing.type: Easing.OutCubic } }

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0

                            // Main stage: Hero welcome OR live conversation history
                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true

                                // Empty Welcome Hero (matches laptop.png & Phone.png exactly)
                                Item {
                                    id: heroView
                                    anchors.fill: parent
                                    readonly property bool shown: Wryden.messages.length === 0
                                    opacity: shown ? 1.0 : 0.0
                                    visible: opacity > 0.01
                                    Behavior on opacity {
                                        NumberAnimation { duration: 260; easing.type: Easing.OutCubic }
                                    }

                                    Column {
                                        anchors.centerIn: parent
                                        anchors.verticalCenterOffset: root.mobile ? -16 : 6
                                        width: Math.min(parent.width - 36, 760)
                                        spacing: 0

                                        // Emblem + Breathing Emerald Aura
                                        Item {
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            width: root.mobile ? 124 : 138
                                            height: root.mobile ? 124 : 138

                                            opacity: root.entered ? 1.0 : 0.0
                                            scale: root.entered ? 1.0 : 0.90
                                            Behavior on opacity {
                                                NumberAnimation { duration: Theme.durationEntrance; easing.type: Easing.OutCubic }
                                            }
                                            Behavior on scale {
                                                NumberAnimation { duration: 560; easing.type: Easing.OutCubic }
                                            }

                                            // Soft glowing halo directly behind compass rose
                                            Image {
                                                id: emblemHalo
                                                anchors.centerIn: parent
                                                width: root.mobile ? 220 : 320
                                                height: root.mobile ? 220 : 320
                                                source: "qrc:/Resources/WrydenGlow.svg"
                                                fillMode: Image.PreserveAspectFit
                                                smooth: true
                                                opacity: root.mobile ? 0.50 : 1.0

                                                SequentialAnimation on scale {
                                                    running: heroView.shown
                                                    loops: Animation.Infinite
                                                    NumberAnimation {
                                                        from: 0.95
                                                        to: 1.06
                                                        duration: 2800
                                                        easing.type: Easing.InOutSine
                                                    }
                                                    NumberAnimation {
                                                        from: 1.06
                                                        to: 0.95
                                                        duration: 2800
                                                        easing.type: Easing.InOutSine
                                                    }
                                                }

                                                SequentialAnimation on opacity {
                                                    running: heroView.shown
                                                    loops: Animation.Infinite
                                                    NumberAnimation {
                                                        from: root.mobile ? 0.34 : 0.80
                                                        to: root.mobile ? 0.54 : 1.0
                                                        duration: 2800
                                                        easing.type: Easing.InOutSine
                                                    }
                                                    NumberAnimation {
                                                        from: root.mobile ? 0.54 : 1.0
                                                        to: root.mobile ? 0.34 : 0.80
                                                        duration: 2800
                                                        easing.type: Easing.InOutSine
                                                    }
                                                }
                                            }

                                            // Razor-sharp vector compass rose emblem
                                            Image {
                                                anchors.centerIn: parent
                                                width: root.mobile ? 106 : 114
                                                height: root.mobile ? 106 : 114
                                                source: "qrc:/Resources/WrydenEmblem.svg"
                                                sourceSize.width: 256
                                                sourceSize.height: 256
                                                fillMode: Image.PreserveAspectFit
                                                smooth: true
                                                mipmap: true
                                            }
                                        }

                                        Item { width: 1; height: root.mobile ? 18 : 20 }

                                        // Serif Headline
                                        Text {
                                            width: parent.width
                                            text: "What shall we work on?"
                                            color: Theme.text
                                            font.family: Theme.serifFont
                                            font.pixelSize: root.mobile ? 28 : 42
                                            font.letterSpacing: -0.35
                                            horizontalAlignment: Text.AlignHCenter
                                            wrapMode: Text.WordWrap

                                            opacity: root.entered ? 1.0 : 0.0
                                            transform: Translate {
                                                y: root.entered ? 0 : 10
                                                Behavior on y {
                                                    NumberAnimation { duration: 400; easing.type: Easing.OutCubic }
                                                }
                                            }
                                            Behavior on opacity {
                                                NumberAnimation { duration: 380; easing.type: Easing.OutCubic }
                                            }
                                        }

                                        Item { width: 1; height: root.mobile ? 16 : 18 }

                                        // Subtitle Pill Badge (with emerald dot on desktop, clean muted pill on mobile)
                                        Rectangle {
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            height: root.mobile ? 31 : 33
                                            width: badgeRow.implicitWidth + (root.mobile ? 30 : 28)
                                            radius: height / 2
                                            color: root.mobile ? "#131917" : "#141c19"
                                            border.width: 1
                                            border.color: root.mobile ? "#222b28" : "#293530"

                                            opacity: root.entered ? 1.0 : 0.0
                                            transform: Translate {
                                                y: root.entered ? 0 : 10
                                                Behavior on y {
                                                    NumberAnimation { duration: 600; easing.type: Easing.OutCubic }
                                                }
                                            }
                                            Behavior on opacity {
                                                NumberAnimation { duration: 600; easing.type: Easing.OutCubic }
                                            }

                                            Row {
                                                id: badgeRow
                                                anchors.centerIn: parent
                                                spacing: 8

                                                // Subtle emerald status dot (desktop reference)
                                                Rectangle {
                                                    visible: !root.mobile
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    width: 6
                                                    height: 6
                                                    radius: 3
                                                    color: Theme.accentBright

                                                    Rectangle {
                                                        anchors.centerIn: parent
                                                        width: 12
                                                        height: 12
                                                        radius: 6
                                                        color: Theme.accentBright
                                                        opacity: 0.22
                                                    }
                                                }

                                                Text {
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    text: "Your AI workspace, powered by Wryden."
                                                    color: root.mobile ? Theme.secondaryText : "#b8c3be"
                                                    font.family: Theme.sansFont
                                                    font.pixelSize: 13
                                                    font.letterSpacing: 0.05
                                                }
                                            }
                                        }
                                    }
                                }

                                // Active Conversation List (top-left aligned with clean readable measure)
                                ListView {
                                    id: messageList
                                    anchors.fill: parent
                                    anchors.margins: 0
                                    readonly property bool shown: Wryden.messages.length > 0
                                    opacity: shown ? 1.0 : 0.0
                                    visible: opacity > 0.01
                                    Behavior on opacity {
                                        NumberAnimation { duration: 240; easing.type: Easing.OutCubic }
                                    }

                                    clip: true
                                    spacing: 0
                                    topMargin: 20
                                    bottomMargin: 20
                                    boundsBehavior: Flickable.StopAtBounds
                                    model: Wryden.messages

                                    onCountChanged: {
                                        Qt.callLater(function() {
                                            if (messageList.count > 0)
                                                messageList.positionViewAtEnd()
                                        })
                                    }

                                    ScrollBar.vertical: ScrollBar {
                                        policy: ScrollBar.AsNeeded
                                        contentItem: Rectangle {
                                            implicitWidth: 5
                                            radius: 2.5
                                            color: Theme.borderStrong
                                            opacity: 0.65
                                        }
                                    }

                                    delegate: Item {
                                        required property var modelData
                                        required property int index
                                        readonly property bool isUser: modelData.role === "user"
                                        width: ListView.view.width
                                        height: msgColumn.implicitHeight + 22

                                        Column {
                                            id: msgColumn
                                            anchors.left: parent.left
                                            anchors.right: parent.right
                                            anchors.leftMargin: root.mobile ? 18 : 28
                                            anchors.rightMargin: root.mobile ? 18 : 28
                                            anchors.top: parent.top
                                            anchors.topMargin: 10
                                            spacing: 6

                                            Row {
                                                spacing: 8
                                                Rectangle {
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    width: 7
                                                    height: 7
                                                    radius: 3.5
                                                    color: isUser ? Theme.accentBright : Theme.borderStrong
                                                }
                                                Text {
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    text: isUser ? "You" : "Wryden"
                                                    color: isUser ? Theme.accentBright : Theme.secondaryText
                                                    font.family: Theme.sansFont
                                                    font.weight: Font.DemiBold
                                                    font.pixelSize: 12
                                                }
                                            }

                                            Text {
                                                width: parent.width
                                                text: modelData.text
                                                wrapMode: Text.Wrap
                                                color: Theme.text
                                                font.family: Theme.sansFont
                                                font.pixelSize: 15
                                                lineHeight: 1.48
                                                textFormat: Text.PlainText
                                            }
                                        }
                                    }

                                    footer: Item {
                                        width: ListView.view.width
                                        height: root.isGenerating ? 36 : 0
                                        visible: root.isGenerating

                                        Row {
                                            anchors.left: parent.left
                                            anchors.leftMargin: root.mobile ? 18 : 28
                                            anchors.verticalCenter: parent.verticalCenter
                                            spacing: 8

                                            Rectangle {
                                                id: pulseDot
                                                anchors.verticalCenter: parent.verticalCenter
                                                width: 7
                                                height: 7
                                                radius: 3.5
                                                color: Theme.accentBright
                                                SequentialAnimation on opacity {
                                                    running: root.isGenerating
                                                    loops: Animation.Infinite
                                                    NumberAnimation { from: 0.35; to: 1.0; duration: 600; easing.type: Easing.InOutSine }
                                                    NumberAnimation { from: 1.0; to: 0.35; duration: 600; easing.type: Easing.InOutSine }
                                                }
                                            }
                                            Text {
                                                anchors.verticalCenter: parent.verticalCenter
                                                text: Wryden.status + "..."
                                                color: Theme.secondaryText
                                                font.family: Theme.sansFont
                                                font.pixelSize: 13
                                            }
                                        }
                                    }
                                }
                            }

                            // ── Composer Area (Desktop Rounded Card vs Mobile Pill Capsule) ──
                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.bottomMargin: root.mobile ? 18 : 42
                                spacing: 12

                                opacity: root.entered ? 1.0 : 0.0
                                transform: Translate {
                                    y: root.entered ? 0 : 14
                                    Behavior on y {
                                        NumberAnimation { duration: 560; easing.type: Easing.OutCubic }
                                    }
                                }
                                Behavior on opacity {
                                    NumberAnimation { duration: 560; easing.type: Easing.OutCubic }
                                }

                                // Desktop Composer Card (always razor-centered, matches laptop.png)
                                Item {
                                    visible: !root.mobile
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: desktopComposerCard.height

                                    Rectangle {
                                        id: desktopComposerCard
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: Math.min(parent.width - 56, Theme.composerMaxWidth)
                                        height: Math.max(122, Math.min(220, desktopInput.contentHeight + 76))
                                        radius: Theme.composerRadius
                                        color: Theme.surface
                                        border.width: 1
                                        border.color: desktopInput.activeFocus ? Theme.accentBorder : Theme.borderStrong

                                        Behavior on border.color {
                                            ColorAnimation { duration: Theme.durationFast }
                                        }

                                        ColumnLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 18
                                            anchors.rightMargin: 14
                                            anchors.topMargin: 15
                                            anchors.bottomMargin: 12
                                            spacing: 8

                                            Item {
                                                Layout.fillWidth: true
                                                Layout.fillHeight: true

                                                // Italic placeholder shown separately so typed user text stays crisp & upright
                                                Text {
                                                    anchors.left: parent.left
                                                    anchors.top: parent.top
                                                    text: "Message Wryden..."
                                                    color: Theme.mutedText
                                                    font.family: Theme.sansFont
                                                    font.pixelSize: 15
                                                    font.italic: true
                                                    visible: desktopInput.text.length === 0
                                                }

                                                Flickable {
                                                    anchors.fill: parent
                                                    contentWidth: width
                                                    contentHeight: desktopInput.contentHeight
                                                    clip: true
                                                    boundsBehavior: Flickable.StopAtBounds

                                                    TextEdit {
                                                        id: desktopInput
                                                        width: parent.width
                                                        text: root.composerText
                                                        onTextChanged: {
                                                            if (root.composerText !== text)
                                                                root.composerText = text
                                                        }
                                                        color: Theme.text
                                                        selectedTextColor: Theme.background
                                                        selectionColor: Theme.accentBright
                                                        font.family: Theme.sansFont
                                                        font.pixelSize: 15
                                                        wrapMode: TextEdit.Wrap
                                                        selectByMouse: true
                                                        cursorVisible: activeFocus

                                                        Keys.onPressed: function(event) {
                                                            if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                                                                    && !(event.modifiers & Qt.ShiftModifier)) {
                                                                root.submitComposer()
                                                                event.accepted = true
                                                            }
                                                        }
                                                    }
                                                }
                                            }

                                            // Bottom action bar: "+" on left, mic + emerald send on right
                                            RowLayout {
                                                Layout.fillWidth: true
                                                Layout.preferredHeight: 34
                                                spacing: 8

                                                ChromeIconButton {
                                                    implicitWidth: 32
                                                    implicitHeight: 32
                                                    cornerRadius: 7
                                                    enabled: false
                                                    iconSource: "qrc:/Resources/Plus.svg"
                                                    iconSize: 16
                                                    bgColor: Theme.surfaceRaised
                                                    strokeColor: Theme.border
                                                    opacity: 0.9
                                                }

                                                Item { Layout.fillWidth: true }

                                                ChromeIconButton {
                                                    implicitWidth: 32
                                                    implicitHeight: 32
                                                    cornerRadius: 7
                                                    enabled: false
                                                    iconSource: "qrc:/Resources/Mic.svg"
                                                    iconSize: 16
                                                    bgColor: Theme.surfaceRaised
                                                    strokeColor: Theme.border
                                                    opacity: 0.85
                                                }

                                                AbstractButton {
                                                    id: desktopSendBtn
                                                    implicitWidth: 32
                                                    implicitHeight: 32
                                                    hoverEnabled: true
                                                    enabled: root.isGenerating || root.composerText.trim().length > 0
                                                    onClicked: root.submitComposer()

                                                    scale: desktopSendBtn.pressed ? 0.92 : 1.0
                                                    Behavior on scale {
                                                        NumberAnimation { duration: Theme.durationFast; easing.type: Easing.OutCubic }
                                                    }

                                                    background: Rectangle {
                                                        radius: 8
                                                        color: desktopSendBtn.down
                                                               ? Theme.accentPressed
                                                               : (desktopSendBtn.hovered && desktopSendBtn.enabled
                                                                  ? Theme.accentHover : Theme.accent)
                                                        opacity: desktopSendBtn.enabled ? 1.0 : 0.90
                                                        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                                                        Behavior on opacity { ColorAnimation { duration: Theme.durationFast } }
                                                    }

                                                    contentItem: Item {
                                                        VectorIcon {
                                                            anchors.centerIn: parent
                                                            size: 16
                                                            source: root.isGenerating
                                                                    ? "qrc:/Resources/Stop.svg"
                                                                    : "qrc:/Resources/Send.svg"
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }

                                // Mobile Pill Composer (matches Phone.png)
                                Rectangle {
                                    visible: root.mobile
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 20
                                    Layout.rightMargin: 20
                                    Layout.preferredHeight: 52
                                    radius: 26
                                    color: "#131917"
                                    border.width: 1
                                    border.color: mobileInput.activeFocus ? Theme.accentBorder : "#262f2b"

                                    Behavior on border.color {
                                        ColorAnimation { duration: Theme.durationFast }
                                    }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 9
                                        anchors.rightMargin: 8
                                        spacing: 8

                                        ChromeIconButton {
                                            implicitWidth: 34
                                            implicitHeight: 34
                                            cornerRadius: 17
                                            enabled: false
                                            iconSource: "qrc:/Resources/Plus.svg"
                                            iconSize: 16
                                            bgColor: "#1f2724"
                                            strokeColor: "transparent"
                                            opacity: 0.92
                                        }

                                        TextField {
                                            id: mobileInput
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            text: root.composerText
                                            onTextChanged: {
                                                if (root.composerText !== text)
                                                    root.composerText = text
                                            }
                                            placeholderText: "Message Wryden..."
                                            placeholderTextColor: Theme.mutedText
                                            color: Theme.text
                                            selectedTextColor: Theme.background
                                            selectionColor: Theme.accentBright
                                            font.family: Theme.sansFont
                                            font.pixelSize: 15
                                            leftPadding: 4
                                            rightPadding: 4
                                            verticalAlignment: TextInput.AlignVCenter
                                            onAccepted: root.submitComposer()
                                            background: Item {}
                                        }

                                        ChromeIconButton {
                                            implicitWidth: 32
                                            implicitHeight: 32
                                            cornerRadius: 16
                                            enabled: false
                                            iconSource: "qrc:/Resources/Mic.svg"
                                            iconSize: 17
                                            bgColor: "transparent"
                                            strokeColor: "transparent"
                                            opacity: 0.85
                                        }

                                        AbstractButton {
                                            id: mobileSendBtn
                                            implicitWidth: 36
                                            implicitHeight: 36
                                            hoverEnabled: true
                                            enabled: root.isGenerating || root.composerText.trim().length > 0
                                            onClicked: root.submitComposer()

                                            scale: mobileSendBtn.pressed ? 0.92 : 1.0
                                            Behavior on scale {
                                                NumberAnimation { duration: Theme.durationFast; easing.type: Easing.OutCubic }
                                            }

                                            background: Rectangle {
                                                radius: 18
                                                color: mobileSendBtn.down
                                                       ? Theme.accentPressed
                                                       : (mobileSendBtn.hovered && mobileSendBtn.enabled
                                                          ? Theme.accentHover : Theme.accent)
                                                opacity: mobileSendBtn.enabled ? 1.0 : 0.92
                                                Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                                                Behavior on opacity { ColorAnimation { duration: Theme.durationFast } }
                                            }

                                            contentItem: Item {
                                                VectorIcon {
                                                    anchors.centerIn: parent
                                                    size: 16
                                                    source: root.isGenerating
                                                            ? "qrc:/Resources/Stop.svg"
                                                            : "qrc:/Resources/Send.svg"
                                                }
                                            }
                                        }
                                    }
                                }

                                // Mobile footer watermark ("Wryden · Artnae" matching Phone.png)
                                Text {
                                    visible: root.mobile
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.topMargin: 2
                                    text: "Wryden  ·  Artnae"
                                    color: Theme.mutedText
                                    font.family: Theme.serifFont
                                    font.pixelSize: 13
                                    font.italic: true
                                    font.letterSpacing: 0.4
                                }
                            }
                        }
                    }

                    // ── Page 1: Projects ──
                    Item {
                        id: projectsPage
                        anchors.fill: parent
                        readonly property bool active: root.page === "Projects"
                        opacity: active ? 1.0 : 0.0
                        visible: opacity > 0.01
                        transform: Translate {
                            y: projectsPage.active ? 0 : 12
                            Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                        }
                        Behavior on opacity { NumberAnimation { duration: 210; easing.type: Easing.OutCubic } }

                        ListView {
                            anchors.fill: parent
                            anchors.margins: 32
                            spacing: 10
                            clip: true
                            model: Wryden.projects

                            delegate: Rectangle {
                                required property var modelData
                                width: ListView.view.width
                                height: 68
                                radius: 12
                                color: Theme.surface
                                border.width: 1
                                border.color: Theme.border

                                Column {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.margins: 18
                                    spacing: 4
                                    Text {
                                        text: modelData.name
                                        color: Theme.text
                                        font.family: Theme.sansFont
                                        font.pixelSize: 15
                                        font.weight: Font.Medium
                                    }
                                    Text {
                                        visible: (modelData.description || "").length > 0
                                        text: modelData.description || ""
                                        color: Theme.secondaryText
                                        font.family: Theme.sansFont
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                        width: parent.width
                                    }
                                }
                            }
                        }

                        Text {
                            visible: (Wryden.projects || []).length === 0
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.margins: 32
                            text: "No projects yet."
                            color: Theme.mutedText
                            font.family: Theme.sansFont
                            font.pixelSize: 14
                        }
                    }

                    // ── Page 2: Memory (top-left aligned) ──
                    Item {
                        id: memoryPage
                        anchors.fill: parent
                        readonly property bool active: root.page === "Memory"
                        opacity: active ? 1.0 : 0.0
                        visible: opacity > 0.01
                        transform: Translate {
                            y: memoryPage.active ? 0 : 12
                            Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                        }
                        Behavior on opacity { NumberAnimation { duration: 210; easing.type: Easing.OutCubic } }

                        ListView {
                            anchors.fill: parent
                            anchors.margins: 0
                            spacing: 8
                            clip: true
                            model: Wryden.memories

                            delegate: Rectangle {
                                required property var modelData
                                width: ListView.view.width
                                height: 68
                                radius: 12
                                color: Theme.surface
                                border.width: 1
                                border.color: Theme.border
                                Text {
                                    anchors.fill: parent
                                    anchors.margins: 18
                                    verticalAlignment: Text.AlignVCenter
                                    text: modelData.text
                                    color: Theme.text
                                    font.family: Theme.sansFont
                                    font.pixelSize: 14
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        Text {
                            visible: (Wryden.memories || []).length === 0
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.margins: 24
                            text: "No memories stored yet."
                            color: Theme.mutedText
                            font.family: Theme.sansFont
                            font.pixelSize: 14
                        }
                    }

                    // ── Page 3: Tools (top-left aligned) ──
                    Item {
                        id: toolsPage
                        anchors.fill: parent
                        readonly property bool active: root.page === "Tools"
                        opacity: active ? 1.0 : 0.0
                        visible: opacity > 0.01
                        transform: Translate {
                            y: toolsPage.active ? 0 : 12
                            Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                        }
                        Behavior on opacity { NumberAnimation { duration: 210; easing.type: Easing.OutCubic } }

                        ListView {
                            anchors.fill: parent
                            anchors.margins: 0
                            spacing: 8
                            clip: true
                            model: Wryden.tools

                            delegate: Rectangle {
                                required property var modelData
                                width: ListView.view.width
                                height: 68
                                radius: 12
                                color: Theme.surface
                                border.width: 1
                                border.color: Theme.border
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 18
                                    spacing: 10
                                    Text {
                                        text: modelData.name
                                        color: Theme.accentBright
                                        font.family: Theme.sansFont
                                        font.pixelSize: 14
                                        font.weight: Font.Medium
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "—  " + modelData.description
                                        color: Theme.secondaryText
                                        font.family: Theme.sansFont
                                        font.pixelSize: 14
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                        }

                        Text {
                            visible: (Wryden.tools || []).length === 0
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.margins: 24
                            text: "No tools registered."
                            color: Theme.mutedText
                            font.family: Theme.sansFont
                            font.pixelSize: 14
                        }
                    }

                    // ── Page 4: Skills (top-left aligned) ──
                    Item {
                        id: skillsPage
                        anchors.fill: parent
                        readonly property bool active: root.page === "Skills"
                        opacity: active ? 1.0 : 0.0
                        visible: opacity > 0.01
                        transform: Translate {
                            y: skillsPage.active ? 0 : 12
                            Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                        }
                        Behavior on opacity { NumberAnimation { duration: 210; easing.type: Easing.OutCubic } }

                        ListView {
                            anchors.fill: parent
                            anchors.margins: 0
                            spacing: 8
                            clip: true
                            model: Wryden.skills

                            delegate: AbstractButton {
                                id: skillRow
                                required property var modelData
                                width: ListView.view.width
                                height: 68
                                hoverEnabled: true
                                onClicked: Wryden.activateSkill(modelData.name)

                                background: Rectangle {
                                    radius: 12
                                    color: skillRow.hovered ? Theme.surfaceRaised : Theme.surface
                                    border.width: 1
                                    border.color: skillRow.hovered ? Theme.borderStrong : Theme.border
                                    Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                                    Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }
                                }

                                contentItem: RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 18
                                    spacing: 10
                                    Text {
                                        text: modelData.name
                                        color: Theme.accentBright
                                        font.family: Theme.sansFont
                                        font.pixelSize: 14
                                        font.weight: Font.Medium
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: "—  " + modelData.description
                                        color: Theme.secondaryText
                                        font.family: Theme.sansFont
                                        font.pixelSize: 14
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                        }

                        Text {
                            visible: (Wryden.skills || []).length === 0
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.margins: 24
                            text: "No skills installed."
                            color: Theme.mutedText
                            font.family: Theme.sansFont
                            font.pixelSize: 14
                        }
                    }

                    // ── Page 5: Settings ──
                    Item {
                        id: settingsPage
                        anchors.fill: parent
                        readonly property bool active: root.page === "Settings"
                        opacity: active ? 1.0 : 0.0
                        visible: opacity > 0.01
                        transform: Translate {
                            y: settingsPage.active ? 0 : 12
                            Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                        }
                        Behavior on opacity { NumberAnimation { duration: 210; easing.type: Easing.OutCubic } }

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.margins: 32
                            spacing: 16

                            Text {
                                text: "Settings"
                                color: Theme.text
                                font.family: Theme.serifFont
                                font.pixelSize: 28
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.maximumWidth: 540
                                Layout.preferredHeight: statusCol.implicitHeight + 32
                                radius: 14
                                color: Theme.surface
                                border.width: 1
                                border.color: Theme.border

                                Column {
                                    id: statusCol
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.margins: 18
                                    spacing: 8

                                    Row {
                                        spacing: 8
                                        Rectangle {
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: 7
                                            height: 7
                                            radius: 3.5
                                            color: Wryden.status === "Ready" ? Theme.accentBright : Theme.secondaryText
                                        }
                                        Text {
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: "Status: " + Wryden.status
                                            color: Theme.text
                                            font.family: Theme.sansFont
                                            font.pixelSize: 14
                                        }
                                    }

                                    Text {
                                        visible: Wryden.error.length > 0
                                        width: parent.width
                                        wrapMode: Text.WordWrap
                                        text: Wryden.error
                                        color: Theme.danger
                                        font.family: Theme.sansFont
                                        font.pixelSize: 13
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

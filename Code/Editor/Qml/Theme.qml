pragma Singleton
import QtQuick

QtObject {
    // Deep forest-obsidian palette sampled from Docs/Image/laptop.png and Phone.png
    readonly property color background: "#080c0b"
    readonly property color sidebar: "#0e1412"
    readonly property color surface: "#17201d"
    readonly property color surfaceSoft: "#121917"
    readonly property color surfaceRaised: "#1d2724"
    readonly property color surfaceHover: "#24302c"
    readonly property color surfaceActive: "#1f2b27"

    readonly property color text: "#eef2f0"
    readonly property color secondaryText: "#a4aea9"
    readonly property color mutedText: "#727e79"

    readonly property color accent: "#2d9876"
    readonly property color accentHover: "#36ad87"
    readonly property color accentPressed: "#257f62"
    readonly property color accentBright: "#4bc99f"
    readonly property color accentSoft: "#19352b"
    readonly property color accentBorder: "#326e5a"

    readonly property color border: "#27312d"
    readonly property color borderStrong: "#35423d"
    readonly property color borderSubtle: "#1b2421"
    readonly property color danger: "#e09a9a"

    // Typography
    readonly property string serifFont: "Georgia"
    readonly property string sansFont: "Noto Sans"

    // Layout metrics matching reference proportions
    readonly property int sidebarWidth: 280
    readonly property int headerHeight: 60
    readonly property int mobileHeaderHeight: 58
    readonly property int composerMaxWidth: 640
    readonly property int composerRadius: 16
    readonly property int pillRadius: 999

    // Motion timings
    readonly property int durationFast: 130
    readonly property int durationNormal: 200
    readonly property int durationSlow: 320
    readonly property int durationEntrance: 480
}

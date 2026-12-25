pragma Singleton
import QtQuick
import QuantPrep

QtObject {
    // Tonal layers, darkest first. The top of each page (and the app bar) is lifted a little toward
    // backgroundTop, fading into the background; cards fade from surfaceTop into surface.
    readonly property color background: "#111A2E"
    readonly property color backgroundTop: "#1C2B4B"
    readonly property color surface: "#17223A"
    readonly property color surfaceTop: "#1E2B47"
    readonly property color surfaceHigh: "#24324F"
    readonly property color border: "#2B3D5E"
    // A faint light edge along the top of raised things (icons, cards); mostly transparent.
    readonly property color sheen: "#1AFFFFFF"
    readonly property color text: "#E6F1FF"
    readonly property color textMuted: "#A9B8CE"
    readonly property color accent: "#34F5C5"
    readonly property color accentText: "#02140F"
    readonly property color blue: "#4DA8FF"
    readonly property color orange: "#FFB454"
    readonly property color danger: "#FF5C7A"
    readonly property color warning: "#FFC861"
    // The terminal accent: a cyan for HUD lines and corner brackets.
    readonly property color neon: "#38E1FF"
    // A dark wash over the background scene, so text on it stays easy to read, and the outline given to text
    // that sits straight on the scene (launcher labels, section headings).
    readonly property color sceneWash: "#070B1A"
    readonly property real sceneWashOpacity: 0.38
    readonly property color textHalo: "#C0070B1A"
    // Behind an open dialog or sheet (Material's own is a pale wash).
    readonly property color dim: Qt.rgba(0, 0, 0, 0.55)
    // Monospaced type for labels, tags, clocks and scores (digits keep their width as they change).
    readonly property string fontMono: "DejaVu Sans Mono"

    // Highlighter colours: bright marker backgrounds with dark text, readable on the dark theme.
    readonly property var highlightColors: ["#F7D354", "#7EE2A8", "#8EC5FF", "#FF9FCB"]
    readonly property var highlightNames: ["Yellow", "Green", "Blue", "Pink"]
    readonly property color highlightInk: "#10141C"
    readonly property color selection: "#3B6EA8"

    // Paper-white for cards and dice drawn on the dark theme.
    readonly property color paper: "#F4F1EA"

    // Corner radii: cards, small controls (fields, tiles), large cards and bottom sheets.
    readonly property int radius: 12
    readonly property int radiusSmall: 8
    readonly property int radiusLarge: 16
    readonly property int radiusSheet: 24
    // The minimum height of anything you tap.
    readonly property int tapTarget: 48

    // Type scale (pixel sizes).
    readonly property int fontDisplay: 56
    readonly property int fontAppBar: 20
    readonly property int fontHeadline: 22
    readonly property int fontTitle: 17
    readonly property int fontBody: 14
    readonly property int fontBodySmall: 13
    readonly property int fontLabel: 12
    readonly property int fontCaption: 11
    // Headings sit a little tighter than body text; the big score tighter still.
    readonly property real headingSpacing: -0.3
    readonly property real displaySpacing: -1.5
    // Small all-caps section labels.
    readonly property real labelSpacing: 1.6

    // How far the page-top glow reaches.
    readonly property int glowHeight: 280

    // Motion: short and decelerating (OutCubic). Settings › Reduce motion makes them all instant.
    readonly property bool reduceMotion: AppSettings.reduceMotion
    readonly property bool animate: !reduceMotion
    readonly property int motionFast: reduceMotion ? 0 : 120
    readonly property int motionMedium: reduceMotion ? 0 : 180
    readonly property int motionCountUp: reduceMotion ? 0 : 200

    // Form factor. Phones (DeviceInsets.mobile) tap on-screen keypads; on desktop answers are typed on the
    // keyboard and the keypads are hidden, unless Settings › Display turns them on for a touchscreen.
    // Pages ask only usesOnScreenKeypad, never the platform.
    readonly property bool desktop: !DeviceInsets.mobile
    readonly property bool usesOnScreenKeypad: DeviceInsets.mobile || DesktopWindow.keypad
    // The scale the desktop window draws everything at (see Main.qml); always 1 on phones.
    readonly property real zoom: DeviceInsets.mobile ? 1 : DesktopWindow.zoom

    readonly property int gutter: 16
    // Content stops growing past this width on tablets, foldables and desktop windows.
    readonly property int maxContentWidth: 640

    // Cards are slightly see-through, so the background art shows faintly behind them.
    readonly property color cardTop: Qt.rgba(surfaceTop.r, surfaceTop.g, surfaceTop.b, 0.95)
    readonly property color card: Qt.rgba(surface.r, surface.g, surface.b, 0.93)
    // Cards and buttons: how far a card rises as it appears, and how much a pressed button shrinks.
    readonly property int enterRise: reduceMotion ? 0 : 10
    readonly property int motionEnter: reduceMotion ? 0 : 260

    function tint(c, alpha) {
        return Qt.rgba(c.r, c.g, c.b, alpha)
    }

    function clock(seconds) {
        const s = Math.max(0, Math.ceil(seconds))
        const m = Math.floor(s / 60)
        const r = s % 60
        return m + ":" + (r < 10 ? "0" : "") + r
    }
}

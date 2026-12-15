import QtQuick
import QtQuick.Window

// A page's backdrop: golden temples on moonlit hills above water (pre-rendered by tools/render_scene.py), with
// light animation on top: waves and mist drift, lanterns glow and a few stars twinkle.
//
// Built to stay smooth on slow phones:
//  - the scene is a small JPEG (720 × 1560 on phones), decoded once and shared by every page through Qt's
//    image cache; nothing is painted at run time (no Canvas);
//  - everything that moves is a small image moved or faded by Animators, which run on the render thread;
//  - animation stops while the page is hidden or the app is in the background, and with Settings › Reduce motion.
//
// It is laid out in window coordinates, so every page and the app bar above it show the same picture.
Rectangle {
    id: backdrop
    color: "#0A0F24"
    clip: true

    // The app bar shows the picture without the moving parts.
    property bool overlays: true

    // Where this backdrop sits in the window, and the full window size, in unzoomed units.
    property real originY: 0
    readonly property real fullHeight: Math.max(height + originY, (Window.height > 0 ? Window.height : height) / Theme.zoom)
    readonly property real fullWidth: width
    readonly property bool moving: overlays && Theme.animate && visible && Qt.application.state === Qt.ApplicationActive

    // The picture for the window's shape, and where things are in it (fractions; see tools/render_scene.py).
    readonly property bool landscape: fullWidth > fullHeight * 1.1
    readonly property var scene: landscape
        ? { source: "images/scene-landscape.jpg", w: 1600, h: 900, renderWidth: 2400, water: 0.84,
            temples: [[0.5658, 0.5171, 0.8], [0.1037, 0.4102, 0.6], [0.3162, 0.6279, 1.7], [0.7362, 0.5473, 1.35], [0.8879, 0.6325, 1.0]] }
        : { source: "images/scene-portrait.jpg", w: 720, h: 1560, renderWidth: 1200, water: 0.86,
            temples: [[0.3867, 0.5474, 0.7], [0.185, 0.6433, 1.55], [0.7833, 0.6453, 1.25]] }
    // The picture fills the window (cropped) and sits on its bottom edge.
    readonly property real k: Math.max(fullWidth / scene.w, fullHeight / scene.h)
    readonly property real offX: (fullWidth - scene.w * k) / 2
    readonly property real offY: fullHeight - scene.h * k
    function px(fx) { return offX + fx * scene.w * k }
    function py(fy) { return offY + fy * scene.h * k }
    readonly property real waterY: py(scene.water)

    function updateOrigin() {
        const p = backdrop.mapToItem(null, 0, 0)
        const o = Math.max(0, p.y / Theme.zoom)
        if (Math.abs(o - originY) > 0.5)
            originY = o
    }
    Component.onCompleted: Qt.callLater(updateOrigin)
    onHeightChanged: Qt.callLater(updateOrigin)

    Item {
        id: world
        y: -backdrop.originY
        width: backdrop.fullWidth
        height: backdrop.fullHeight

        Image {
            x: backdrop.offX
            y: backdrop.offY
            width: backdrop.scene.w * backdrop.k
            height: backdrop.scene.h * backdrop.k
            source: backdrop.scene.source
            fillMode: Image.Stretch
            smooth: true
            cache: true
        }

        // Dim the scene a little so the text on top stays easy to read.
        Rectangle {
            anchors.fill: parent
            color: Theme.sceneWash
            opacity: Theme.sceneWashOpacity
        }

        Loader {
            anchors.fill: parent
            active: backdrop.overlays
            sourceComponent: Item {
                // Lantern glow at each temple, breathing slowly.
                Repeater {
                    model: backdrop.scene.temples
                    Image {
                        id: lantern
                        required property var modelData
                        required property int index
                        readonly property real unit: backdrop.scene.w / backdrop.scene.renderWidth * backdrop.k
                        width: 130 * modelData[2] * unit
                        height: width
                        x: backdrop.px(modelData[0]) - width / 2
                        y: backdrop.py(modelData[1]) - 62 * modelData[2] * unit - height / 2
                        source: "images/glow.png"
                        opacity: 0.55
                        SequentialAnimation {
                            running: backdrop.moving
                            loops: Animation.Infinite
                            PauseAnimation { duration: index * 600 }
                            OpacityAnimator { target: lantern; from: 0.55; to: 0.95; duration: 2400; easing.type: Easing.InOutSine }
                            OpacityAnimator { target: lantern; from: 0.95; to: 0.55; duration: 2800; easing.type: Easing.InOutSine }
                        }
                    }
                }

                // A few stars that twinkle.
                Repeater {
                    model: 7
                    Rectangle {
                        id: star
                        required property int index
                        x: backdrop.fullWidth * ((index * 0.6180339 + 0.05) % 1)
                        y: backdrop.py(0.42) * ((index * 0.4142135 + 0.1) % 1)
                        width: 3
                        height: 3
                        radius: 1.5
                        color: index % 3 === 0 ? "#FFE3A8" : "white"
                        opacity: 0.25
                        SequentialAnimation {
                            running: backdrop.moving
                            loops: Animation.Infinite
                            PauseAnimation { duration: 300 + index * 650 }
                            OpacityAnimator { target: star; from: 0.25; to: 1; duration: 900; easing.type: Easing.InOutSine }
                            OpacityAnimator { target: star; from: 1; to: 0.2; duration: 1400; easing.type: Easing.InOutSine }
                        }
                    }
                }

                // Mist drifting along the valley, and three bands of waves on the water.
                Repeater {
                    model: [
                        { source: "images/mist.png", y: 0.66, h: 70, tile: 512, opacity: 0.35, duration: 60000, dir: 1 },
                        { source: "images/wave.png", y: 0.885, h: 10, tile: 300, opacity: 0.18, duration: 14000, dir: 1 },
                        { source: "images/wave.png", y: 0.925, h: 14, tile: 420, opacity: 0.24, duration: 11000, dir: -1 },
                        { source: "images/wave.png", y: 0.965, h: 18, tile: 560, opacity: 0.3, duration: 9000, dir: 1 }
                    ]
                    Item {
                        id: band
                        required property var modelData
                        x: 0
                        y: backdrop.py(modelData.y) - height / 2
                        width: backdrop.fullWidth
                        height: modelData.h
                        clip: true
                        opacity: modelData.opacity

                        Row {
                            id: strip
                            Repeater {
                                model: Math.ceil(band.width / band.modelData.tile) + 1
                                Image {
                                    width: band.modelData.tile
                                    height: band.height
                                    source: band.modelData.source
                                    fillMode: Image.Stretch
                                }
                            }
                            // Slide by one tile and repeat: the tiles are seamless, so the loop never jumps.
                            XAnimator on x {
                                running: backdrop.moving
                                loops: Animation.Infinite
                                from: band.modelData.dir > 0 ? -band.modelData.tile : 0
                                to: band.modelData.dir > 0 ? 0 : -band.modelData.tile
                                duration: band.modelData.duration
                            }
                        }
                    }
                }
            }
        }
    }
}

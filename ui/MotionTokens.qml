import QtQuick

// One controller per window. A palette change never creates per-widget color timers.
QtObject {
    id: motion
    readonly property var prefs: shell.motion
    readonly property bool reduced: shell.motionPaused || shell.reducedMotion || prefs.intensity === 0
    readonly property bool efficient: prefs.quality === "efficient"
    readonly property bool full: prefs.quality === "full"
    readonly property real intensity: reduced ? 0 : prefs.intensity / 100
    readonly property int duration: reduced ? 0 : efficient ? Math.min(100, prefs.duration) : prefs.duration
    readonly property int curve: prefs.easing === "linear" ? Easing.Linear : Easing.OutCubic
    readonly property int movement: prefs.easing === "spring" && !efficient ? Easing.OutBack : curve
    readonly property int panels: prefs.panels && !efficient ? duration : 0
    readonly property int indicators: prefs.indicators ? duration : 0
    readonly property int dock: prefs.dock && !efficient ? duration : 0
    readonly property int controls: prefs.controls && !efficient ? duration : 0
    readonly property int fade: prefs.colors && !efficient ? duration : 0

    property var target: shell.tokens
    property var previous: target
    property real progress: 1
    readonly property bool running: tween.running
    readonly property color canvas: blend(previous.canvas, target.canvas)
    readonly property color surface: blend(previous.surface, target.surface)
    readonly property color tint: blend(previous.tint, target.tint)
    readonly property color line: blend(previous.line, target.line)
    readonly property color text: blend(previous.text, target.text)
    readonly property color muted: blend(previous.muted, target.muted)
    readonly property color accent: blend(previous.accent, target.accent)
    function blend(a: color, b: color): color {
        if (progress >= 1) return b
        const t = progress
        return Qt.rgba(a.r*(1-t)+b.r*t, a.g*(1-t)+b.g*t, a.b*(1-t)+b.b*t, 1)
    }
    function retarget() {
        const next = shell.tokens
        // Avoid interpolating through unreadable gray when foreground polarity flips.
        const animate = fade > 0 && next.dark === target.dark && shell.theme !== "contrast"
        tween.stop()
        previous = {canvas, surface, tint, line, text, muted, accent}
        target = next
        progress = animate ? 0 : 1
        if (animate) tween.start()
    }
    Component.onCompleted: { target = shell.tokens; previous = target }
    onFadeChanged: if (!fade && tween && tween.running) tween.complete()
    property Connections changes: Connections {
        target: shell
        function onTokensChanged() { motion.retarget() }
    }
    property NumberAnimation tween: NumberAnimation {
        target: motion
        property: "progress"
        to: 1
        duration: motion.fade
        easing.type: motion.curve
    }
}

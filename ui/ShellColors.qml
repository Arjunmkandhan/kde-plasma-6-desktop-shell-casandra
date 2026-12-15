import QtQuick

QtObject {
    readonly property var applied: shell.paletteFeed.roles
    readonly property string name: shell.theme
    readonly property bool dark: name === "ink"
    readonly property bool sage: name === "sage"
    readonly property color canvas: applied.canvas || (dark ? "#171920" : sage ? "#e5eee6" : "#f6eee6")
    readonly property color surface: applied.surface || (dark ? "#242730" : sage ? "#f4faf5" : "#fffaf4")
    readonly property color text: applied.text || (dark ? "#f7f0eb" : sage ? "#203c34" : "#392b2b")
    readonly property color muted: applied.muted || (dark ? "#c5bbc0" : sage ? "#496156" : "#735e5c")
    readonly property color accent: applied.accent || (dark ? "#f3b6a9" : sage ? "#226049" : "#8d3f47")
    readonly property color tint: applied.tint || (dark ? "#48363c" : sage ? "#d3e7d9" : "#f5dcd6")
    readonly property color line: applied.line || (dark ? "#4d4650" : sage ? "#c8dbcf" : "#e6d6ce")
    readonly property int speed: shell.reducedMotion ? 0 : 155
}

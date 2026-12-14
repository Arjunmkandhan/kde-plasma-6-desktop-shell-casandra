import QtQuick

QtObject {
    readonly property string name: shell.state.config.theme
    readonly property bool dark: name === "ink"
    readonly property bool sage: name === "sage"
    readonly property color canvas: dark ? "#171920" : sage ? "#e5eee6" : "#f6eee6"
    readonly property color surface: dark ? "#242730" : sage ? "#f4faf5" : "#fffaf4"
    readonly property color text: dark ? "#f7f0eb" : sage ? "#203c34" : "#392b2b"
    readonly property color muted: dark ? "#c5bbc0" : sage ? "#496156" : "#735e5c"
    readonly property color accent: dark ? "#f3b6a9" : sage ? "#226049" : "#8d3f47"
    readonly property color tint: dark ? "#48363c" : sage ? "#d3e7d9" : "#f5dcd6"
    readonly property color line: dark ? "#4d4650" : sage ? "#c8dbcf" : "#e6d6ce"
    readonly property int speed: shell.state.config.reduced_motion ? 0 : 155
}

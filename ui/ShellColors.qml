import QtQuick

QtObject {
    property string scope: ""
    readonly property var roles: shell.tokens
    readonly property var design: shell.design
    readonly property color canvas: motionTokens.canvas
    readonly property color surface: motionTokens.surface
    readonly property color tint: motionTokens.tint
    readonly property color accent: roles.accents[scope] || motionTokens.accent
    readonly property color text: motionTokens.text
    readonly property color muted: motionTokens.muted
    readonly property color line: motionTokens.line
    readonly property int radius: design.radius
    readonly property int gap: design.spacing
    readonly property int fontSize: design.text_size
    readonly property int target: Math.max(34, fontSize + 20)
    readonly property int iconSize: design.icon_size
    readonly property color iconColor: design.monochrome ? accent : "transparent"
    readonly property int speed: motionTokens.controls
}

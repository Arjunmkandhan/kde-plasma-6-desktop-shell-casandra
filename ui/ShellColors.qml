import QtQuick

QtObject {
    property string scope: ""
    readonly property var roles: shell.tokens
    readonly property var design: shell.design
    readonly property color canvas: roles.canvas
    readonly property color surface: roles.surface
    readonly property color tint: roles.tint
    readonly property color accent: roles.accents[scope] || roles.accent
    readonly property color text: roles.text
    readonly property color muted: roles.muted
    readonly property color line: roles.line
    readonly property int radius: design.radius
    readonly property int gap: design.spacing
    readonly property int fontSize: design.text_size
    readonly property int target: Math.max(34, fontSize + 20)
    readonly property int iconSize: design.icon_size
    readonly property color iconColor: design.monochrome ? accent : "transparent"
    readonly property int speed: shell.reducedMotion ? 0 : 155
}

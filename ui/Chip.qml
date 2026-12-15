import QtQuick
import QtQuick.Controls.Basic

Button {
    id: button
    property string scope: ""
    property bool prominent: false
    property bool selected: false
    property string hint: ""
    ShellColors { id: colors; scope: button.scope }
    focusPolicy: Qt.StrongFocus
    padding: 3
    implicitHeight: colors.target
    implicitWidth: Math.max(32, label.implicitWidth + 24)
    Accessible.name: hint || text
    ToolTip.visible: hint.length > 0 && hovered
    ToolTip.text: hint.replace(/&/g,"&amp;").replace(/</g,"&lt;")
    ToolTip.delay: 450
    opacity: enabled ? 1 : 0.5
    contentItem: Text {
        id: label
        text: button.text
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        font.pixelSize: colors.fontSize
        font.weight: Font.DemiBold
        color: button.prominent ? colors.surface : (button.selected || colors.roles.accents[button.scope]) ? colors.accent : colors.text
    }
    background: Rectangle {
        radius: Math.min(colors.radius, height / 2)
        color: button.prominent ? colors.accent : button.selected || button.hovered || button.down ? colors.tint : colors.surface
        border.width: button.visualFocus ? 2 : 0
        border.color: button.prominent ? colors.text : colors.accent
        Behavior on color { ColorAnimation { duration: colors.speed } }
    }
}

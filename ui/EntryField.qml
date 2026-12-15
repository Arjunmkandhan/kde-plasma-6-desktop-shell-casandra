import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

TextField {
    id: field
    ShellColors { id: colors }
    Layout.fillWidth: true
    Accessible.name: placeholderText
    font.pixelSize: colors.fontSize
    color: colors.text
    placeholderTextColor: colors.muted
    leftPadding: 12
    implicitHeight: 38
    background: Rectangle {
        color:colors.surface
        border.color:field.activeFocus ? colors.accent : colors.line
        radius:Math.min(12,colors.radius)
    }
}

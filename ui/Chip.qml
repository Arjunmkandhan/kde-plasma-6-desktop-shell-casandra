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
    Accessible.name: button.hint || button.text
    Accessible.description: button.hint && button.hint!==button.text ? button.text : ""
    Accessible.onPressAction: if (enabled) clicked()
    scale: down && motionTokens.controls ? 1 - 0.06 * motionTokens.intensity : 1
    Behavior on scale { NumberAnimation { duration: motionTokens.controls; easing.type: motionTokens.movement } }
    onPressed: if (motionTokens.full && motionTokens.controls) pulse.active = true
    Loader {
        id: pulse
        active: false
        anchors.fill: parent
        sourceComponent: Rectangle {
            id: ripple
            radius: height / 2
            color: button.prominent ? colors.surface : colors.accent
            opacity: 0
            ParallelAnimation {
                running: true
                NumberAnimation { target: ripple; property: "scale"; from: 0.35; to: 1; duration: motionTokens.controls }
                NumberAnimation { target: ripple; property: "opacity"; from: 0.35 * motionTokens.intensity; to: 0; duration: motionTokens.controls }
                onStopped: pulse.active = false
            }
        }
    }
    padding: 3
    implicitHeight: colors.target
    implicitWidth: Math.max(32, label.implicitWidth + 24)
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
        border.width: button.visualFocus ? 3 : 0
        border.color: button.visualFocus ? colors.text : colors.accent

    }
}

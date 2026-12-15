import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    readonly property ShellColors colors: ShellColors {}
    Layout.fillWidth: true
    implicitHeight: content.implicitHeight + 30
    radius: 18
    color: colors.surface
    default property alias body: content.data
    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 15
        spacing: 10
    }
}

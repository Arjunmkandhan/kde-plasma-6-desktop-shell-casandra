import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Text {
    readonly property ShellColors colors: ShellColors {}
    Layout.fillWidth: true
    color: colors.muted
    wrapMode: Text.Wrap
    font.pixelSize: colors.fontSize - 1
    textFormat: Text.PlainText
}

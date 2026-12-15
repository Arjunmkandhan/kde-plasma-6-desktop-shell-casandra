import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Text {
    readonly property ShellColors colors: ShellColors {}
    color: colors.text
    font.pixelSize: colors.fontSize + 2
    font.weight: Font.DemiBold
    textFormat: Text.PlainText
}

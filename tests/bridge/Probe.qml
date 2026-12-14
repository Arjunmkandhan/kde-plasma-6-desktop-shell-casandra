import QtQuick
Rectangle {
    width: 600
    height: 48
    property int seconds: 0
    property int row: 0
    property string desktop
    Row {
        Repeater {
            model: 100
            Rectangle {
                required property int index
                width: 6
                height: 4
                color: index === row ? "red" : "gray"
            }
        }
    }
    Text {
        anchors.centerIn: parent
        text: new Date(seconds * 1000).toLocaleTimeString() + "  " + desktop
        NumberAnimation on opacity { from: 0; to: 1; duration: 150 }
    }
}

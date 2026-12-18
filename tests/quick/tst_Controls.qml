import QtQuick
import QtTest
import "../../ui" as Shell

Item {
    id: shell
    width: 350
    height: 220
    readonly property var tokens: ({accents: {}})
    readonly property var design: ({radius: 10, spacing: 6, text_size: 18, icon_size: 20})
    QtObject {
        id: motionTokens
        property color canvas: "black"
        property color surface: "black"
        property color accent: "yellow"
        property color text: "white"
        property color muted: "silver"
        property color line: "white"
        property color tint: "navy"
        property int controls: 0
        property real intensity: 0
        property bool full: false
        property int movement: Easing.Linear
    }
    Shell.ConfirmChip { id: confirm; label: "Remove" }
    SignalSpy { id: approvals; target: confirm; signalName: "confirmed" }
    Shell.BoardTile {
        id: caption
        anchors.bottom: parent.bottom
        width: 340
        height: 120
        manifest: ({title: "Reading", kind: "label", text: "<b>literal</b>"})
    }
    TestCase {
        name: "Controls"
        when: windowShown
        function test_confirmByKeyboard() {
            confirm.forceActiveFocus()
            keyClick(Qt.Key_Space)
            compare(approvals.count, 0)
            verify(confirm.selected)
            keyClick(Qt.Key_Space)
            compare(approvals.count, 1)
            verify(!confirm.selected)
        }
        function test_label() {
            compare(caption.value, "<b>literal</b>")
            compare(caption.Accessible.name, "Reading <b>literal</b>")
            verify(caption.height <= shell.height)
        }
    }
}

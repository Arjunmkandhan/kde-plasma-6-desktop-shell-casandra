import QtQuick
import QtQuick.Controls.Basic

Grid {
    id: strip
    required property bool vertical
    required property int unit
    required property int limit
    readonly property var spaces: shell.desks.list
    readonly property string style: shell.state.config.style
    readonly property bool mini: style==="grid"
    readonly property int capacity: style==="carousel" ? 3 : (mini ? 2 : 1) * (style==="names" ? 3 : limit)
    readonly property int first: Math.max(0,Math.min(spaces.length-capacity,
        spaces.findIndex(d=>d.id===shell.desks.current)-Math.floor(capacity/2)))
    spacing: mini?2:4
    columns: mini && spaces.length ? (vertical?2:Math.ceil(Math.min(spaces.length,capacity+1)/2)) : vertical?1:28
    ShellColors { id: tones; scope: "workspaces" }
    Repeater {
        model: strip.spaces.slice(strip.first,strip.first+strip.capacity)
        delegate: Chip {
            id: indicator
            scope: "workspaces"
            required property var modelData
            readonly property bool current: modelData.id===shell.desks.current
            readonly property int number: modelData.index+1
            readonly property var tasks: shell.windows.list.filter(w=>!w.sticky&&w.desks.includes(modelData.id))
            readonly property string count: shell.windows.available ? tasks.length.toString() : "?"
            property bool dot: strip.style==="dots"||strip.style==="pills"
            width: strip.mini ? 15 : strip.vertical ? strip.unit :
                    strip.style==="names" ? Math.min(94,implicitWidth) : strip.style==="hybrid" ? 58 :
                    dot ? (current&&strip.style==="pills" ? 36 : 23) : strip.unit
            height: strip.mini ? 15 : strip.unit
            text: dot || strip.mini ? "" : strip.style==="names"&&!strip.vertical ? modelData.name :
                strip.style==="icons" ? (current?"◆":"◇") :
                strip.style==="counts" ? count : strip.style==="hybrid"&&!strip.vertical ? number+" · "+count : number
            prominent: current && !dot
            selected: drop.containsDrag
            hint: modelData.name + " · Desktop " + number + (shell.windows.available ? " · "+count+" windows":"")
            Keys.onMenuPressed: shell.workspaceMenu()
            onClicked: shell.desks.perform("switch",modelData.id)
            Rectangle {
                anchors.centerIn: parent
                visible: indicator.dot
                width: indicator.current&&strip.style==="pills"&&!strip.vertical?28:9
                height: indicator.current&&strip.style==="pills"&&strip.vertical?25:9
                radius: 5
                color: indicator.current?tones.accent:tones.line
                Behavior on width { NumberAnimation { duration: motionTokens.indicators; easing.type: motionTokens.movement } }
                Behavior on height { NumberAnimation { duration: motionTokens.indicators; easing.type: motionTokens.movement } }
            }
            Rectangle {
                visible: !indicator.dot&&!strip.mini&&indicator.tasks.length>0
                width: 4; height: 4; radius: 2
                anchors.bottom: parent.bottom; anchors.bottomMargin: 3
                anchors.horizontalCenter: parent.horizontalCenter
                color: indicator.current?tones.surface:tones.accent
            }
            DropArea {
                id: drop
                anchors.fill: parent
                keys: ["casandra-window"]
                onDropped: event => {
                    shell.windowAction(event.source.windowId,"move",indicator.modelData.id)
                    event.accept()
                }
            }
            TapHandler { acceptedButtons: Qt.RightButton; onTapped: shell.workspaceMenu() }
        }
    }
    Chip {
        visible: !strip.spaces.length || strip.spaces.length>strip.capacity
        width: strip.mini?15:strip.unit; height: strip.mini?15:strip.unit
        text: strip.spaces.length ? "…" : "◫"
        hint: shell.desks.status || "All workspaces"
        onClicked: shell.section("workspaces")
    }
}

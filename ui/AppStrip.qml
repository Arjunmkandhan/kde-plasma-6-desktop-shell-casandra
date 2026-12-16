import QtQuick
import QtQuick.Controls.Basic

Grid {
    id: strip
    required property int unit
    required property bool vertical
    required property int limit
    readonly property string mode: shell.state.config.dock_mode
    readonly property bool covered: shell.windows.list.some(w=>w.active&&(w.fullscreen||w.maximized))
    readonly property bool collapse: mode==="hover"||(mode==="intelligent"&&covered)
    readonly property bool expanded: hover.hovered||shell.editing||(shell.dock.revealed ? collapse : !collapse)
    readonly property var entries: shell.dock.groups
    columns: vertical?1:32
    spacing: 3
    ShellColors { id: tones; scope: "dock" }
    HoverHandler { id: hover }
    move: Transition {
        enabled: motionTokens.dock > 0
        NumberAnimation { properties: "x,y"; duration: motionTokens.dock; easing.type: motionTokens.curve }
    }
    add: Transition {
        enabled: motionTokens.dock > 0
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: motionTokens.dock }
    }
    Repeater {
        model: strip.expanded ? strip.entries.slice(0,strip.limit) : []
        delegate: Button {
            id: app
            required property var modelData
            readonly property var tasks: modelData.windows
            readonly property string name: modelData.name
            width: strip.unit; height: strip.unit
            Accessible.name: name
            ToolTip.visible: hovered && !drag.active
            ToolTip.text: name.replace(/&/g,"&amp;").replace(/</g,"&lt;")
            ToolTip.delay: 350
            scale: hovered && motionTokens.dock ? 1 + 0.14 * motionTokens.intensity : 1
            Behavior on scale { NumberAnimation { duration: motionTokens.dock; easing.type: motionTokens.movement } }
            background: Rectangle {
                radius: Math.min(12,tones.radius)
                color: app.modelData.active || app.hovered ? tones.tint : tones.surface
                border.width: app.visualFocus||app.modelData.attention?2:0
                border.color: tones.accent
            }
            readonly property string overrideName: shell.state.config.icon_overrides[modelData.id] || ""
            icon.name: overrideName && shell.dock.hasIcon(overrideName) ? overrideName : modelData.icon
            icon.width: tones.iconSize; icon.height: tones.iconSize; icon.color: tones.iconColor
            text: icon.name ? "" : name.slice(0,1)
            palette.buttonText: tones.text
            onClicked: {
                if (!tasks.length && modelData.launchable) shell.dock.launch(modelData.id,"")
                else if (tasks.length===1)
                    shell.windowAction(tasks[0].id,tasks[0].active&&tasks[0].canMinimize ? "minimize":"focus","")
                else shell.section("dock")
            }
            Keys.onMenuPressed: shell.section("dock")
            TapHandler {acceptedButtons: Qt.RightButton; onTapped: shell.section("dock")}
            TapHandler {
                acceptedButtons: Qt.MiddleButton
                enabled: app.modelData.launchable
                onTapped: shell.dock.launch(app.modelData.id,"")
            }
            Rectangle {
                color: tones.accent; radius: 2
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                visible: app.tasks.length>0
                width: app.tasks.length>1?16:6; height: 3
            }
            Rectangle {
                id: ghost
                readonly property string windowId: app.tasks.length===1?app.tasks[0].id:""
                width: 20; height:20; radius:10; color:tones.accent
                visible: drag.active
                Drag.keys: ["casandra-window"]
                Drag.hotSpot.x: 10; Drag.hotSpot.y: 10
            }
            DragHandler {
                id: drag
                enabled: app.tasks.length===1&&app.tasks[0].canMove
                target: ghost
                onActiveChanged: {
                    if (active) ghost.Drag.active=true
                    else { ghost.Drag.drop(); ghost.x=0;ghost.y=0 }
                }
            }
        }
    }
    Chip {
        scope: "dock"
        width: strip.unit; height: strip.unit
        text: strip.entries.length>strip.limit?"…":"＋"
        hint: qsTr("Application dock and pinning")
        onClicked: shell.section("dock")
    }
}

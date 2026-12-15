import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root
    ShellColors { id: colors }
    ShellColors { id: trayColors; scope: "tray" }
    readonly property var cfg: shell.state.config
    readonly property bool vertical: cfg.edge === "left" || cfg.edge === "right"
    readonly property int inset: (shell.panel ? 0 : 32) + (cfg.floating ? 8 : 0)
    readonly property int axis: vertical ? rail.height : rail.width
    readonly property int unit: Math.min(34, cfg.thickness - 8)
    readonly property bool compact: axis < 530
    color: shell.panel ? "transparent" : colors.canvas
    function shown(ids) {
        return ids.filter(id => cfg.disabled.indexOf(id) === -1).join(",")
    }
    function dashboard() {
        if (cfg.dashboard.enabled) shell.action("dashboard.toggle")
        else open()
    }
    function open() { shell.action("settings.open") }
    Shortcut { sequence: "Ctrl+,"; onActivated: root.open() }
    Shortcut { sequence: "Escape"; enabled: !shell.dashboard.opened; onActivated: shell.action("shell.disable") }
    function mask() {
        shell.updateMask(Qt.rect(rail.x,rail.y,rail.width,rail.height))
    }
    Rectangle {
        id: rail
        anchors.fill: parent
        anchors.margins: root.inset
        radius: root.cfg.floating ? Math.min(colors.radius, width/2, height/2) : 0
        color: Qt.rgba(colors.surface.r, colors.surface.g, colors.surface.b, root.cfg.theme !== "contrast" ? colors.design.opacity/100 : 1)
        border.width: colors.design.outline ? 1 : 0
        border.color: colors.line
        clip: true
        onWidthChanged: Qt.callLater(root.mask)
        onHeightChanged: Qt.callLater(root.mask)
        onXChanged: Qt.callLater(root.mask)
        onYChanged: Qt.callLater(root.mask)
        Component.onCompleted: Qt.callLater(root.mask)
        Behavior on radius { NumberAnimation { duration: motionTokens.panels; easing.type: motionTokens.curve } }
        Component { id: workspaces; WorkspaceStrip { vertical: root.vertical; unit: root.unit; limit: root.compact ? 2 : 5 } }
        Component { id: dock; AppStrip { vertical: root.vertical; unit: root.unit; limit: root.compact ? 2 : 5 } }
        component Zone: Grid {
            id: zone
            required property string ids
            columns: root.vertical ? 1 : 10
            spacing: Math.round(colors.gap * 0.4)
            move: Transition {
                enabled: motionTokens.panels > 0
                NumberAnimation { properties: "x,y"; duration: motionTokens.panels; easing.type: motionTokens.curve }
            }
            add: Transition {
                id: arrivals
                enabled: motionTokens.full && motionTokens.panels > 0
                SequentialAnimation {
                    PropertyAction { property: "opacity"; value: 0 }
                    PauseAnimation { duration: 18 * Math.max(0, arrivals.ViewTransition.index) }
                    NumberAnimation { property: "opacity"; to: 1; duration: motionTokens.panels }
                }
            }
            Repeater {
                model: zone.ids.length ? zone.ids.split(",") : []
                delegate: Loader {
                    id: slot
                    required property string modelData
                    sourceComponent: modelData === "tray" ? tray :
                        modelData === "workspaces" ? workspaces : modelData === "dock" ? dock :
                        modelData === "clock" ? clockWidget :
                        modelData === "date" ? calendar : identity
                }
            }
        }
        Component {
            id: identity
            Chip {
                scope: "session"
                text: root.vertical || root.compact ? "✣" : "✣   Casandra"
                width: root.vertical || root.compact ? root.unit : implicitWidth
                height: root.unit
                hint: "Open Casandra settings"
                selected: true
                onClicked: root.open()
            }
        }
        Component {
            id: calendar
            Chip {
                width: root.vertical ? root.unit : implicitWidth
                height: root.unit
                scope: "date"
                text: Qt.formatDateTime(shell.now,root.vertical ? "dd" : root.compact ? "ddd d" : "ddd, d MMM")
                hint: Qt.formatDateTime(shell.now, "dddd, d MMMM yyyy") + (root.cfg.dashboard.enabled ? " · Dashboard" : " · Settings")
                onClicked: root.dashboard()
            }
        }
        Component {
            id: clockWidget
            Chip {
                scope: "clock"
                property string fmt: (root.cfg.military ? "HH:mm" : "hh:mm") + (root.cfg.seconds ? ":ss" : "")
                                      + (root.cfg.military ? "" : " AP")
                text: Qt.formatDateTime(shell.now, fmt).replace(/[: ]/g,root.vertical ? "\n" : "$&")
                width: root.vertical ? root.unit : implicitWidth
                height: root.vertical ? (text.split("\n").length * 19 + 14) : root.unit
                hint: root.cfg.dashboard.enabled ? "Dashboard" : "Clock settings"
                prominent: true
                onClicked: root.dashboard()
            }
        }
        Component {
            id: tray
            Grid {
                columns: root.vertical ? 1 : 10
                spacing: 2
                Repeater {
                    model: shell.items.slice(0,root.compact ? 2 : 6)
                    delegate: Button {
                        id: itemButton
                        required property var modelData
                        width: root.unit
                        height: root.unit
                        icon.name: modelData.icon
                        icon.source: modelData.image
                        icon.color: trayColors.iconColor
                        icon.width: trayColors.iconSize
                        icon.height: trayColors.iconSize
                        text: modelData.icon || modelData.image ? "" : modelData.title.slice(0,1)
                        Accessible.name: modelData.title
                        ToolTip.visible: hovered
                        ToolTip.text: modelData.title.replace(/&/g,"&amp;").replace(/</g,"&lt;")
                        ToolTip.delay: 350
                        background: Rectangle {
                            radius: width / 2
                            color: itemButton.hovered || itemButton.visualFocus || itemButton.modelData.attention ? colors.tint : colors.surface
                            border.width: itemButton.modelData.attention || itemButton.visualFocus ? 2 : 0
                            border.color: trayColors.accent
                        }
                        onClicked: shell.trayAction(modelData.id,false)
                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            onTapped: shell.trayAction(itemButton.modelData.id,true)
                        }
                        Keys.onMenuPressed: shell.trayAction(modelData.id,true)
                    }
                }
                Chip {
                    visible: shell.items.length > (root.compact ? 2 : 6)
                    text: "…"
                    hint: "All tray items"
                    height: root.unit
                    width: root.unit
                    onClicked: root.open()
                }
            }
        }
        Zone {
            id: start
            ids: root.shown(root.cfg.start)
            x: root.vertical ? (parent.width-width)/2 : 10
            y: root.vertical ? 10 : (parent.height-height)/2
            visible: root.axis > length + last.length + 78
            readonly property real length: root.vertical ? height : width
        }
        Zone {
            id: middle
            ids: root.shown(root.cfg.center)
            readonly property real length: root.vertical ? height : width
            readonly property real before: start.visible ? start.length+16 : 8
            readonly property real after: (last.visible ? last.length : 0) + root.unit + 22
            readonly property real offset: Math.max(before,Math.min((root.axis-length)/2,root.axis-length-after))
            visible: root.axis >= before + length + after
            x: root.vertical ? (parent.width-width)/2 : offset
            y: root.vertical ? offset : (parent.height-height)/2
        }
        Zone {
            id: last
            ids: root.shown(root.cfg.end)
            readonly property real length: root.vertical ? height : width
            visible: root.axis > length + root.unit + 26
            x: root.vertical ? (parent.width-width)/2 : parent.width-width-root.unit-15
            y: root.vertical ? parent.height-height-root.unit-15 : (parent.height-height)/2
        }
        Chip {
            id: settings
            objectName: "settingsButton"
            width: root.unit
            height: root.unit
            x: root.vertical ? (parent.width-width)/2 : parent.width-width-8
            y: root.vertical ? parent.height-height-8 : (parent.height-height)/2
            text: !middle.visible || !last.visible || !start.visible ? "…" : "⚙︎"
            hint: "Settings and all widgets"
            selected: true
            onClicked: root.open()
        }
    }
}

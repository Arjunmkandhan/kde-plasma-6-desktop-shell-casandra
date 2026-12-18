import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    LayoutMirroring.enabled: shell.rightToLeft
    LayoutMirroring.childrenInherit: true
    id: root
    ShellColors { id: colors }
    readonly property var drawer: shell.dashboard
    readonly property var cfg: shell.state.config
    readonly property var tabs: (cfg.dashboard.tabs.length===3 ? cfg.dashboard.tabs.concat(shell.extraTabs) : cfg.dashboard.tabs)
        .filter(t=>t==="home" || t==="workspaces" || (t==="media" && cfg.media.enabled && !shell.state.readOnly) || shell.extraTabs.includes(t))
    readonly property var names: ({home:qsTr("Today"),media:qsTr("Media"),workspaces:qsTr("Workspaces"),controls:qsTr("Controls"),metrics:qsTr("Performance"),notifications:qsTr("Inbox"),launcher:qsTr("Launch")})
    color: colors.canvas
    radius: colors.radius + 4
    border.color: colors.line
    border.width: colors.design.outline ? 1 : 0
    function switchTab(step) {
        drawer.select(tabs[(tabs.indexOf(drawer.page)+tabs.length+step)%tabs.length])
    }
    function settings(name) { drawer.dismiss(); shell.section(name) }
    Shortcut { sequence: "Ctrl+Tab"; onActivated: root.switchTab(1) }
    Shortcut { sequence: "Ctrl+Shift+Tab"; onActivated: root.switchTab(-1) }
    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged() {
            const item = root.Window.window.activeFocusItem
            if (!item || !viewport.contentItem) return
            let p = item.parent
            while (p && p !== viewport.contentItem) p = p.parent
            if (!p) return
            const y = item.mapToItem(viewport,0,0).y;
            (viewport.contentItem as Flickable).contentY += y < 0 ? y : Math.max(0,y+item.height-viewport.availableHeight)
        }
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10
        RowLayout {
            Title { text: qsTr("Casandra"); font.pixelSize: 21 }
            Item { Layout.fillWidth: true }
            Chip { text: qsTr("Settings"); hint: qsTr("Dashboard settings"); onClicked: root.settings("dashboard") }
            Chip { text: "×"; hint: qsTr("Close dashboard"); onClicked: root.drawer.dismiss() }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Repeater {
                model: root.tabs
                delegate: Chip {
                    required property string modelData
                    objectName: "tab-"+modelData
                    text: root.names[modelData]
                    prominent: root.drawer.page === modelData
                    focus: prominent
                    onClicked: root.drawer.select(modelData)
                    Keys.onLeftPressed: root.switchTab(-1)
                    Keys.onRightPressed: root.switchTab(1)
                }
            }
        }
        ScrollView {
            id: viewport
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            clip: true
            Loader {
                id: page
                objectName: "dashboard-content"
                active: root.drawer.opened
                width: viewport.availableWidth - 8
                sourceComponent: {
                    switch(root.drawer.page){
                        case "workspaces": return spaces
                        case "media": return media
                        case "controls": case "metrics": return controls
                        case "notifications": return inbox
                        case "launcher": return launcher
                        default: return home
                    }
                }
                onLoaded: { (viewport.contentItem as Flickable).contentY = 0; intro.restart() }
                ParallelAnimation {
                    id: intro
                    NumberAnimation { target: page; property: "opacity"; from: 0.5; to: 1; duration: motionTokens.panels }
                    NumberAnimation { target: page; property: "x"; from: 22 * motionTokens.intensity; to: 0; duration: motionTokens.panels; easing.type: motionTokens.curve }
                }
                onActiveChanged: if (!active) intro.stop()
            }
        }
    }
    Component {
        id: home
        ColumnLayout {
            spacing: colors.gap
            RowLayout {
                Text {
                    text: Qt.formatDateTime(root.drawer.now, (root.cfg.military ? "HH:mm" : "hh:mm") +
                          (root.cfg.seconds ? ":ss" : "") + (root.cfg.military ? "" : " AP"))
                    font.pixelSize: root.width < 400 ? 26 : 34
                    font.weight: Font.DemiBold
                    color: colors.accent
                }
                Description {
                    horizontalAlignment: Text.AlignRight
                    text: Qt.formatDateTime(root.drawer.now,"dddd, d MMM") + "\n" + (root.drawer.session.zone || "")
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                visible: !shell.state.readOnly
                Chip { text: qsTr("Widgets"); onClicked: root.settings("desktop widgets") }
                Chip { text: qsTr("Study"); onClicked: shell.openHub("tasks") }
                Chip { text: qsTr("Projects"); onClicked: shell.openHub("projects") }
                Chip { text: qsTr("Accounts"); onClicked: shell.openHub("github") }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                visible: !shell.state.readOnly && root.cfg.studio.packages.length>0
                enabled: !shell.state.dirty && !shell.saving
                Repeater {
                    model: parent.visible ? root.cfg.studio.layouts : []
                    delegate: Chip {
                        required property var modelData
                        text: modelData.name
                        selected: text===root.cfg.studio.selected
                        hint: qsTr("Set manual widget profile to %1").arg(text)
                        onClicked: shell.chooseLayout(text)
                    }
                }
            }
            Description {
                visible: !shell.state.readOnly && root.cfg.studio.packages.length>0
                text: qsTr("Active layout: %1 (%2)").arg(shell.studio.profile).arg(shell.studio.reason)
            }
            Repeater {
                model: root.cfg.dashboard.cards.filter(c => !root.cfg.dashboard.collapsed.includes(c) &&
                        (c !== "weather" || (root.cfg.weather.enabled && !shell.state.readOnly)))
                delegate: Loader {
                    required property string modelData
                    Layout.fillWidth: true
                    sourceComponent: modelData==="calendar" ? calendar : modelData==="weather" ? weather : sessionCard
                }
            }
        }
    }
    Component { id: calendar; MonthCard {} }
    Component { id: controls; Controls {} }
    Component { id: inbox; Notices {} }
    Component { id: launcher; Launcher {} }
    Component { id: media; MediaCard {} }
    Component {
        id: sessionCard
        Card {
            RowLayout {
                Rectangle {
                    Layout.preferredWidth: 44; Layout.preferredHeight: 44; radius: 22; color: colors.tint
                    Title {
                        anchors.centerIn: parent
                        visible: avatar.status !== Image.Ready
                        text: (root.drawer.session.user || "?").slice(0,1).toUpperCase()
                    }
                    Image {
                        id: avatar
                        anchors.fill: parent
                        sourceSize: Qt.size(88,88)
                        asynchronous: true
                        source: root.drawer.session.avatar || ""
                        fillMode: Image.PreserveAspectFit
                    }
                }
                ColumnLayout {
                    Title { text: root.drawer.session.user || ""; elide: Text.ElideRight; Layout.fillWidth: true }
                    Description { text: root.drawer.session.system || "" }
                }
            }
            Description {
                text: [root.drawer.session.desktop,root.drawer.session.session,
                    root.drawer.session.uptime ? "Up "+root.drawer.session.uptime : ""].filter(Boolean).join("   ·   ")
            }
        }
    }
    Component {
        id: weather
        Card {
            Title { text: root.cfg.weather.label || "Weather"; Layout.fillWidth: true; elide: Text.ElideRight }
            Description {
                visible: !!shell.weather.current.condition
                text: shell.weather.current.condition ? Math.round(shell.weather.current.temperature)+" °C   ·   "+
                      shell.weather.current.condition+"   ·   "+Math.round(shell.weather.current.wind)+" km/h wind" : ""
            }
            Description {
                text: shell.weather.status + (shell.weather.current.time ? "   ·   " +
                    Math.max(0,Math.floor((root.drawer.now.getTime()/1000-shell.weather.current.time)/60))+" min ago" : "")
            }
            RowLayout {
                Chip { text: qsTr("Open-Meteo"); hint: qsTr("Weather data by Open-Meteo · CC BY 4.0"); onClicked: Qt.openUrlExternally("https://open-meteo.com/") }
                Chip { text: qsTr("Retry"); enabled: shell.weather.retryable; onClicked: shell.weather.retry() }
                Chip { text: qsTr("Edit"); onClicked: root.settings("weather") }
            }
        }
    }
    Component {
        id: spaces
        Card {
            Title { text: qsTr("Workspaces") }
            Description { text: shell.desks.status || "Switch to a KWin desktop"; visible: !shell.desks.list.length || text.length > 0 }
            Repeater {
                model: shell.desks.list
                delegate: Chip {
                    required property var modelData
                    Layout.fillWidth: true
                    prominent: shell.desks.current === modelData.id
                    text: (modelData.index+1)+"   ·   "+modelData.name
                    enabled: !shell.desks.busy
                    onClicked: { shell.desks.perform("switch",modelData.id); root.drawer.dismiss() }
                }
            }
            Chip { text: qsTr("Workspace settings"); onClicked: root.settings("workspaces") }
        }
    }
}

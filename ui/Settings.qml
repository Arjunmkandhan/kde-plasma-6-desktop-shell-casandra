import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    LayoutMirroring.enabled: shell.rightToLeft
    LayoutMirroring.childrenInherit: true
    id: root
    readonly property bool mirrored: LayoutMirroring.enabled
    property alias filter: search.text
    property bool recording: false
    ShellColors { id: colors }
    readonly property var cfg: shell.state.config
    readonly property var zones: ["start","center","end"]
    readonly property var names: shell.widgets
    // Keep the keyboard's current control in view on short displays.
    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged() {
            const item = root.Window.window.activeFocusItem
            if (!item || !scroll.contentItem) return
            let parent = item.parent
            while (parent && parent !== scroll.contentItem) parent = parent.parent
            if (!parent) return
            const y = item.mapToItem(scroll, 0, 0).y
            const delta = y < 0 ? y : Math.max(0, y+item.height-scroll.availableHeight)
            if (delta) (scroll.contentItem as Flickable).contentY += delta
        }
    }
    color: colors.canvas
    function edit(key,value) {
        const next = Object.assign({},cfg)
        next[key] = value
        if ((key === "dashboard" || key === "media") && !value.enabled) {
            next.shortcuts = Object.assign({}, cfg.shortcuts)
            delete next.shortcuts["media.toggle"]
            if (key === "dashboard") {
                delete next.shortcuts["launcher.toggle"]
                delete next.shortcuts["controls.toggle"]
                delete next.shortcuts["notifications.toggle"]
            }
            if (key === "dashboard") delete next.shortcuts["dashboard.toggle"]
        }
        if(key === "services"){
            next.shortcuts=Object.assign({},cfg.shortcuts)
            for (const feature of ["launcher","notifications"])
                if(value.disabled.includes(feature))delete next.shortcuts[feature+".toggle"]
            if(["audio","network","bluetooth","display","power","privacy"].every(f=>value.disabled.includes(f)))
                delete next.shortcuts["controls.toggle"]
        }
        shell.preview(next)
    }
    function relocate(id,zone,offset) {
        let next = JSON.parse(JSON.stringify(cfg))
        const old = zones.find(z => next[z].includes(id))
        const index = next[old].indexOf(id)
        next[old].splice(index,1)
        next[zone].splice(old === zone ? index+offset : next[zone].length,0,id)
        shell.preview(next)
    }
    function matches(words) { return words.toLowerCase().includes(search.text.trim().toLowerCase()) }
    Shortcut { sequence: "Escape"; enabled: !root.recording; onActivated: shell.closeSettings() }
    Shortcut { sequence: StandardKey.Save; enabled: !root.recording && !shell.state.readOnly && !shell.saving; onActivated: shell.save() }
    Shortcut { sequence: "Ctrl+F"; enabled: !root.recording; onActivated: search.forceActiveFocus() }
    Shortcut { sequence: "Ctrl+Z"; enabled: !root.recording && !search.activeFocus; onActivated: shell.cancel() }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: colors.gap + 2
        RowLayout {
            Title { text: qsTr("Casandra"); font.pixelSize: 25 }
            Item { Layout.fillWidth: true }
            Chip {
                text: qsTr("Stop shell")
                hint: qsTr("Close Casandra and release the panel")
                enabled: !shell.saving
                onClicked: shell.action("shell.disable")
            }
        }
        Description {
            text: shell.panel ? "Live panel  ·  Choose an unused edge. Closing settings discards unsaved edits."
                              : "Windowed preview  ·  Changes appear immediately. Your Plasma panel stays in place."
        }
        Description {
            visible: text.length > 0
            color: colors.accent
            text: shell.error || shell.state.warning || shell.dock.status
        }
        TextField {
            id: search
            onTextChanged: Qt.callLater(()=>(scroll.contentItem as Flickable).contentY=0)
            objectName: "search"
            Layout.fillWidth: true
            placeholderText: qsTr("Find a setting…")
            Accessible.name: qsTr("Find a setting")
            focus: true
            leftPadding: 15
            color: colors.text
            placeholderTextColor: colors.muted
            implicitHeight: 38
            background: Rectangle {
                radius: Math.min(14,colors.radius)
                color: colors.surface
                border.color: search.activeFocus ? colors.accent : colors.line
            }
        }
        ScrollView {
            id: scroll
            Layout.fillHeight: true
            Layout.fillWidth: true
            contentWidth: availableWidth
            clip: true
            enabled: !shell.saving
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ColumnLayout {
                width: scroll.availableWidth - 12
                spacing: colors.gap + 2
                DesignSettings { id: designCard; editor: root }
                Card {
                    id: appearance
                    visible: root.matches("bar position appearance floating edge top bottom left right size thickness")
                    Title { text: qsTr("Bar placement") }
                    RowLayout {
                        Repeater {
                            model: ["top","bottom","left","right"]
                            delegate: Chip {
                                required property string modelData
                                objectName: "edge-" + modelData
                                text: modelData[0].toUpperCase() + modelData.slice(1)
                                selected: root.cfg.edge === modelData
                                onClicked: root.edit("edge",modelData)
                            }
                        }
                    }
                    RowLayout {
                        Description { text: "Thickness   " + root.cfg.thickness + " px" }
                        Slider {
                            from: 40; to: 72; stepSize: 2
                            value: root.cfg.thickness
                            Accessible.name: qsTr("Bar thickness")
                            onMoved: root.edit("thickness",Math.round(value))
                        }
                    }
                    RowLayout {
                        Chip { text: qsTr("Floating"); selected: root.cfg.floating; onClicked: root.edit("floating",!selected) }

                    }
                }
                MotionSettings { id: motionCard; editor: root }
                Card {
                    visible: root.matches("clock time 24 hour seconds")
                    Title { text: qsTr("Clock") }
                    RowLayout {
                        Chip { text: "24-hour"; selected: root.cfg.military; onClicked: root.edit("military",!selected) }
                        Chip { text: qsTr("Seconds"); selected: root.cfg.seconds; onClicked: root.edit("seconds",!selected) }
                        Item { Layout.fillWidth: true }
                        Title { text: Qt.formatDateTime(shell.now,root.cfg.military ? "HH:mm" : "hh:mm AP"); visible: !root.cfg.disabled.includes("clock") }
                    }
                }
                Card {
                    visible: root.matches("widgets layout order position session casandra date time clock system tray")
                    Title { text: qsTr("Widgets") }
                    Description { text: qsTr("Move widgets within a section or select a different section. The settings button stays accessible.") }
                    Repeater {
                        model: Object.keys(root.names)
                        delegate: ColumnLayout {
                            id: widget
                            required property string modelData
                            readonly property string zone: root.zones.find(z => root.cfg[z].includes(modelData))
                            readonly property int pos: root.cfg[zone].indexOf(modelData)
                            readonly property bool off: root.cfg.disabled.includes(modelData)
                            Layout.fillWidth: true
                            RowLayout {
                                Title { text: root.names[widget.modelData]; font.pixelSize: 14 }
                                Item { Layout.fillWidth: true }
                                Chip {
                                    objectName: "toggle-" + widget.modelData
                                    text: selected ? "On" : "Off"
                                    enabled: widget.modelData!=="tray" || (shell.trayBuilt && !shell.state.readOnly)
                                    selected: !widget.off && (widget.modelData!=="tray" || shell.trayBuilt)
                                    hint: "Toggle " + root.names[widget.modelData]
                                    onClicked: root.edit("disabled",widget.off ? root.cfg.disabled.filter(v => v!==widget.modelData) : root.cfg.disabled.concat([widget.modelData]))
                                }
                            }
                            RowLayout {
                                enabled: !widget.off && (widget.modelData!=="tray" || shell.trayBuilt)
                                Repeater {
                                    model: root.zones
                                    delegate: Chip {
                                        required property string modelData
                                        objectName: widget.modelData+"-"+modelData
                                        selected: widget.zone === modelData
                                        text: modelData[0].toUpperCase()+modelData.slice(1)
                                        hint: root.names[widget.modelData]+" · "+modelData
                                        onClicked: root.relocate(widget.modelData,modelData,0)
                                    }
                                }
                                Item { Layout.fillWidth: true }
                                Chip { text: "↑"; Layout.preferredWidth: 32; enabled: widget.pos>0; hint: qsTr("Move earlier"); onClicked: root.relocate(widget.modelData,widget.zone,-1) }
                                Chip { text: "↓"; Layout.preferredWidth: 32; enabled: widget.pos<root.cfg[widget.zone].length-1; hint: qsTr("Move later"); onClicked: root.relocate(widget.modelData,widget.zone,1) }
                            }
                            Description {
                                text: "Position " + (widget.pos+1) + (widget.modelData==="tray" ? "   ·   " + shell.trayState : "")
                            }
                        }
                    }
                }
                Card {
                    id: accountsCard
                    visible: root.matches("accounts integrations github spotify calendar mail gmail whatsapp telegram discord phone kde connect communications codeforces study notes tasks timer pomodoro developer projects")
                    enabled: !shell.state.readOnly
                    Title { text: qsTr("Accounts & Integrations") }
                    Description { text: qsTr("Connect only the services you choose. Hub changes save separately from appearance settings.") }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 5
                        Chip { text: qsTr("Accounts"); objectName: "open-accounts"; onClicked: shell.openHub("github") }
                        Chip { text: qsTr("Communications"); onClicked: shell.openHub("events") }
                        Chip { text: qsTr("Developer"); onClicked: shell.openHub("projects") }
                        Chip { text: qsTr("Study"); onClicked: shell.openHub("tasks") }
                    }
                }
                StudioSettings { id: studioCard; editor: root }
                ServiceSettings { id: serviceCard; editor: root }
                DashboardSettings { id: dashboardCard; editor: root }
                WorkspaceSettings { id: spacesCard; editor: root }
                WindowSettings { id: windowsCard; editor: root }
                DockSettings { id: dockCard; editor: root }
                WallpaperSettings { id: wallpaperCard; editor: root }
                ShortcutSettings { id: keysCard; editor: root }
                Card {
                    visible: shell.items.length>0 && root.matches("system tray overflow items")
                    Title { text: qsTr("All tray items") }
                    Repeater {
                        model: shell.items
                        delegate: RowLayout {
                            required property var modelData
                            Description { text: modelData.title }
                            Chip { text: qsTr("Open"); onClicked: shell.trayAction(modelData.id,false) }
                            Chip { text: qsTr("Menu"); onClicked: shell.trayAction(modelData.id,true) }
                        }
                    }
                }
                Description {
                    visible: !studioCard.visible && !accountsCard.visible && !serviceCard.visible && !dashboardCard.visible && !motionCard.visible && !designCard.visible && !appearance.visible && !wallpaperCard.visible && !keysCard.visible && !spacesCard.visible && !dockCard.visible && !windowsCard.visible && !root.matches("widgets layout order position session casandra date time clock system tray 24 hour seconds overflow items")
                    text: qsTr("No matching settings")
                }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 4
            enabled: !shell.saving
            Chip { text: qsTr("Defaults"); onClicked: shell.defaults() }
            Chip { text: qsTr("Undo"); enabled: shell.state.dirty; onClicked: shell.cancel() }
            Chip { text: qsTr("Close"); onClicked: shell.closeSettings() }
            Chip {
                objectName: "save"
                text: shell.saving ? qsTr("Saving…") : shell.bindingsDirty ? qsTr("Confirm and save") : qsTr("Save")
                enabled: !shell.state.readOnly
                prominent: true
                onClicked: shell.bindingsDirty ? shell.confirmSave() : shell.save()
            }
        }
    }
}

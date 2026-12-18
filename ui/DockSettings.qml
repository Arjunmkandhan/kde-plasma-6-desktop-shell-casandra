import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Card {
    id: dockCard
    required property var editor
    function movePin(index,delta){
        const pins=editor.cfg.pins.slice()
        pins.splice(index+delta,0,pins.splice(index,1)[0])
        editor.edit("pins",pins)
    }

    function setIcon(appId, name) {
        const next = Object.assign({}, editor.cfg.icon_overrides)
        if (name) next[appId] = name
        else delete next[appId]
        editor.edit("icon_overrides", next)
    }
    visible: editor.matches("dock icons pins taskbar launch group hide application")
    Title { text: "Application dock" }
    Description {
        text: editor.cfg.disabled.includes("dock") ? "Enable the dock in Widgets to manage pins." :
            "Click to focus or minimize. Middle-click to launch again. Intelligent mode collapses for active fullscreen or maximized windows."
    }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Repeater {
            model: ["always","intelligent","hover"]
            delegate: Chip {
                required property string modelData
                text: modelData[0].toUpperCase()+modelData.slice(1)
                selected: editor.cfg.dock_mode===modelData
                onClicked: editor.edit("dock_mode",modelData)
            }
        }
    }
    RowLayout {
        enabled: !editor.cfg.disabled.includes("dock") && !shell.state.readOnly
        EntryField {
            id: appSearch
            Layout.fillWidth: true
            placeholderText: "Find an installed application"
            Accessible.name: placeholderText
            onActiveFocusChanged: if(activeFocus) shell.dock.scan()
        }
        Chip { text: "Refresh"; onClicked: shell.dock.scan() }
    }
    Repeater {
        model: {
            const status = shell.dock.status
            return shell.dock.search(appSearch.text).filter(a=>!editor.cfg.pins.includes(a.id))
        }
        delegate: RowLayout {
            required property var modelData
            Description { text: modelData.name+"  ·  "+modelData.id }
            Chip { text: "Pin"; onClicked: editor.edit("pins",editor.cfg.pins.concat([modelData.id])) }
        }
    }
    Repeater {
        model: shell.dock.groups
        delegate: ColumnLayout {
            id: group
            required property var modelData
            required property int index
            Layout.fillWidth: true
            RowLayout {
                Description { text: group.modelData.name+(group.modelData.windows.length?" · "+group.modelData.windows.length:"") }
                Chip { text: "Open"; visible: group.modelData.launchable; onClicked: shell.dock.launch(group.modelData.id,"") }
                Chip { text: "↑"; hint: "Move earlier"; Layout.preferredWidth: 28; visible: group.modelData.pinned && group.index>0; onClicked: dockCard.movePin(group.index,-1) }
                Chip { text: "↓"; hint: "Move later"; Layout.preferredWidth: 28; visible: group.modelData.pinned && group.index+1<editor.cfg.pins.length; onClicked: dockCard.movePin(group.index,1) }
                Chip {
                    visible: group.modelData.launchable || group.modelData.pinned
                    text: group.modelData.pinned?"Unpin":"Pin"
                    onClicked: editor.edit("pins",group.modelData.pinned ? editor.cfg.pins.filter(p=>p!==group.modelData.id) : editor.cfg.pins.concat([group.modelData.id]))
                }
            }
            RowLayout {
                visible: group.modelData.pinned
                EntryField {
                    id: customIcon
                    placeholderText: "Icon name from your KDE theme"
                    text: editor.cfg.icon_overrides[group.modelData.id] || ""
                    maximumLength: 192
                }
                Chip {
                    text: "Set icon"
                    enabled: customIcon.text.length > 0 && shell.dock.hasIcon(customIcon.text)
                    onClicked: dockCard.setIcon(group.modelData.id, customIcon.text)
                }
                Chip {
                    text: "Clear"
                    onClicked: { dockCard.setIcon(group.modelData.id, ""); customIcon.clear() }
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: group.modelData.actions || []
                    delegate: Chip {
                        required property var modelData
                        text: modelData.name
                        width: Math.min(implicitWidth,235)
                        onClicked: shell.dock.launch(group.modelData.id,modelData.id)
                    }
                }
            }
        }
    }
}

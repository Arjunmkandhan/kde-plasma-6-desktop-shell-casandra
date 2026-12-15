import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Card {
    id: spacesCard
    required property var editor
    visible: editor.matches("workspaces desktop style occupancy grid overview tiles dynamic")
    Title { text: "Workspaces" }
    Description {
        text: shell.desks.status || "KWin · "+shell.desks.list.length+" desktops on all outputs"
    }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Repeater {
            model: ["numbers","dots","pills","icons","names","counts","grid","carousel","hybrid"]
            delegate: Chip {
                required property string modelData
                text: modelData[0].toUpperCase()+modelData.slice(1)
                selected: editor.cfg.style===modelData
                onClicked: editor.edit("style", modelData)
            }
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Repeater {
            model: shell.desks.list
            delegate: Chip {
                required property var modelData
                text: (modelData.index+1)+"  "+modelData.name
                width: Math.min(implicitWidth,210)
                prominent: shell.desks.current===modelData.id
                enabled: !shell.desks.busy
                onClicked: shell.desks.perform("switch",modelData.id)
            }
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Repeater {
            model: ["DynamicDesktopsPrevious","DynamicDesktopsNext","DynamicDesktopsCreate","Overview","Grid View"]
            delegate: Chip {
                required property string modelData
                text: modelData.replace("DynamicDesktops","")
                visible: shell.desks.actions.includes(modelData)
                enabled: !shell.desks.busy
                onClicked: shell.desks.perform(modelData,shell.desks.current)
            }
        }
        Chip { text: "Desktop editor"; onClicked: shell.dock.launch("io.github.Arjunmkandhan.DynamicDesktops","") }
        Chip { text: "Refresh"; onClicked: shell.desks.refresh() }
    }
    Description {
        visible: !shell.desks.actions.includes("DynamicDesktopsCreate")
        text: "Dynamic Desktops actions unavailable. Use the installed script and its editor. For live previews use KDE Overview."
    }
    Repeater {
        model: shell.desks.actions.filter(a=>a.startsWith("DynamicDesktops")||a==="Overview"||a==="Grid View")
        delegate: Description {
            required property string modelData
            text: modelData.replace("DynamicDesktops","Dynamic Desktops · ")+"   "+(shell.keys.nativeKeys(modelData).join("  /  ")||"Unbound")
        }
    }
    Description {
        text: "Use the owner's shortcut to remove the current desktop. To move a window, drag its single-window dock icon onto a desktop or use Grid."
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Card {
    id: windowsCard
    required property var editor
    visible: editor.matches("dock workspaces windows tasks occupancy output monitor controls")
    Title { text: "Windows" }
    Chip {
        selected: editor.cfg.window_access
        text: selected ? "Window tracking on" : "Enable window tracking"
        enabled: !shell.state.readOnly
        onClicked: editor.edit("window_access",!selected)
    }
    Description {
        text: !editor.cfg.window_access ? "Tracking is off. Use pinned launchers and Plasma tasks." :
              shell.windows.available ? "KWin · "+shell.windows.list.length+" visible tasks. Sticky windows are excluded from desktop counts." :
              "KWin window access unavailable. Use Plasma tasks and Grid. No occupancy data is assumed."
    }
    Repeater {
        model: shell.windows.list
        delegate: ColumnLayout {
            id: task
            required property var modelData
            Layout.fillWidth: true
            Description { text: (task.modelData.active?"●  ":"")+task.modelData.title+"   "+task.modelData.output }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: ["focus","minimize","maximize","close"]
                    delegate: Chip {
                        required property string modelData
                        text: modelData==="minimize"&&task.modelData.minimized?"Restore":
                              modelData==="maximize"&&task.modelData.maximized?"Unmaximize":
                              modelData[0].toUpperCase()+modelData.slice(1)
                        visible: modelData==="focus" || task.modelData["can"+modelData[0].toUpperCase()+modelData.slice(1)]
                        onClicked: shell.windowAction(task.modelData.id,modelData,"")
                    }
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: task.modelData.canMove ? shell.desks.list : []
                    delegate: Chip {
                        required property var modelData
                        visible: !task.modelData.desks.includes(modelData.id)
                        text: "To "+(modelData.index+1)
                        hint: "Move to "+modelData.name
                        onClicked: shell.windowAction(task.modelData.id,"move",modelData.id)
                    }
                }
                Repeater {
                    model: task.modelData.canSend && shell.windows.outputs.length>1 ? shell.windows.outputs : []
                    delegate: Chip {
                        required property string modelData
                        text: "To "+modelData
                        visible: task.modelData.output!==modelData
                        onClicked: shell.windowAction(task.modelData.id,"output",modelData)
                    }
                }
            }
        }
    }
}

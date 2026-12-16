import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
ColumnLayout {
    id: root
    readonly property var store:deskHub.data
    readonly property string page:deskHub.page
    enabled:!deskHub.busy
    Card {
        visible:root.page==="tasks"
        EntryField { id: title; placeholderText:"New task"; maximumLength:128; objectName:"task-title"; onAccepted:if(add.enabled)add.clicked() }
        EntryField {
            id: due
            placeholderText:"Optional local deadline · yyyy-MM-dd HH:mm"
            readonly property var date: Date.fromLocaleString(Qt.locale("C"),text,"yyyy-MM-dd HH:mm")
        }
        RowLayout {
            Chip {
                id:add
                objectName:"task-add"
                text:"Add task"
                prominent:true
                enabled:!!title.text.trim() && (!due.text || due.date.getTime()>0)
                onClicked:{
                    deskHub.edit("add",title.text,due.text?Math.floor(due.date.getTime()/1000):0)
                    title.clear();due.clear()
                }
            }
            Description {text:(root.store.tasks||[]).filter(t=>!t.done).length+" open"}
        }
        ListView {
            id: tasks
            Layout.fillWidth:true
            implicitHeight:Math.min(380,contentHeight)
            clip:true
            model:root.store.tasks||[]
            delegate:ColumnLayout {
                id: task
                required property var modelData
                required property int index
                width:tasks.width
                Description { text:task.modelData.text; font.strikeout:task.modelData.done }
                Description { visible:!!task.modelData.due; text:"Due · "+new Date(task.modelData.due*1000).toLocaleString() }
                RowLayout {
                    Chip { text:task.modelData.done?"Reopen":"Done"; onClicked:deskHub.edit("check","",task.index) }
                    ConfirmChip { label:"Delete"; onConfirmed:deskHub.edit("delete","",task.index) }
                }
            }
        }
    }
    Card {
        visible:root.page==="notes"
        Description { text:"Local plain text · save before switching pages. Avoid storing credentials." }
        TextArea {
            id: notes
            objectName:"local-notes"
            Layout.fillWidth:true
            Layout.minimumHeight:180
            text:root.store.notes||""
            wrapMode:TextEdit.Wrap
            textFormat:TextEdit.PlainText
            Accessible.name:"Study notes"
            ShellColors {id:colors}
            color:colors.text
            background:Rectangle { color:colors.canvas; radius:colors.radius }
        }
        RowLayout {
            Chip { text:"Save notes"; prominent:true; onClicked:deskHub.edit("notes",notes.text) }
            Description { text:notes.text===root.store.notes?"Saved":"Unsaved changes" }
        }
    }
    Card {
        id:clock
        visible:root.page==="timer"
        property double now:Date.now()/1000
        readonly property int remaining:root.store.paused||Math.max(0,Math.ceil((root.store.end||0)-now))
        Timer { interval:500; running:clock.visible && !!root.store.end && clock.remaining>0;repeat:true;onTriggered:clock.now=Date.now()/1000 }
        Connections {target:deskHub; function onChanged(){clock.now=Date.now()/1000}}
        Title {
            font.pixelSize:42
            text:clock.remaining?Math.floor(clock.remaining/60)+"∶"+String(clock.remaining%60).padStart(2,"0"):root.store.end?"Finished":"Ready"
        }
        Description { text:"Choose a focus session or a break. Deadlines include time asleep. Keep Casandra running for the completion notification." }
        Flow {
            Layout.fillWidth:true
            spacing:4
            Repeater {
                model:[5,15,25,45,60]
                delegate:Chip {
                    required property int modelData
                    visible:!clock.remaining
                    text:modelData+" min"
                    prominent:modelData===25
                    onClicked:deskHub.edit("start","",modelData)
                }
            }
            Chip { visible:clock.remaining>0; text:root.store.paused?"Resume":"Pause"; onClicked:deskHub.edit(root.store.paused?"resume":"pause") }
            Chip { visible:!!root.store.end||!!root.store.paused; text:"Reset"; onClicked:deskHub.edit("stop") }
        }
    }
    Card {
        visible:root.page==="projects"
        Description { text:"Select up to 20 trusted working trees. Refresh reads Git status locally, including untracked files. Submodules are excluded. Only select repositories whose Git configuration you trust." }
        Flow {
            Layout.fillWidth:true
            spacing:4
            Chip { text:"Choose repository";onClicked:{let p=deskHub.choose("project");if(p)deskHub.edit("project",p)} }
            Chip { text:"Refresh";onClicked:deskHub.inspect() }
        }
        Title { text:"Open with" }
        Flow {
            Layout.fillWidth:true
            spacing:4
            Repeater {
                model:["kate","code","kdevelop","konsole"]
                delegate:Chip {
                    required property string modelData
                    text:modelData
                    prominent:root.store.editor===modelData
                    onClicked:deskHub.edit("editor",modelData)
                }
            }
        }
        Repeater {
            model:root.store.projects||[]
            delegate:ColumnLayout {
                id: project
                required property string modelData
                Description { text:project.modelData }
                Title { text:deskHub.rows.find(row=>row.path===project.modelData)?.detail || "Refresh to inspect"; wrapMode:Text.Wrap; Layout.fillWidth:true }
                RowLayout {
                    Chip {text:"Open";enabled:!!root.store.editor;onClicked:deskHub.open("editor",project.modelData)}
                    ConfirmChip {label:"Forget";onConfirmed:deskHub.edit("remove",project.modelData)}
                }
            }
        }
    }
}

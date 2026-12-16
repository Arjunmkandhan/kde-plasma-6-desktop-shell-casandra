import QtQuick
import QtQuick.Layouts
ColumnLayout {
    id: root
    readonly property bool events:deskHub.page==="events"
    Card {
        visible:root.events
        Title {text:"Local notification events"}
        Description {text:shell.notices.status+". Counts reflect retained notifications by app. Account unread totals may differ."}
        Repeater {
            model: {
                const counts=new Map()
                for(const event of shell.notices.items)counts.set(event.app,1+(counts.get(event.app)||0))
                const rows=[]
                for(const entry of counts.entries())rows.push(entry)
                return rows
            }
            delegate:Description {
                required property var modelData
                text:modelData[0]+" · "+modelData[1]+" local events"
            }
        }
        Chip {text:"History settings";onClicked:shell.section("history")}
    }
    Card {
        visible:!root.events
        Description { text:"KDE Connect manages pairing and permissions. Counts come from the phone notification plugin. Files and clipboard contents leave this computer only after you confirm the destination." }
        Flow {
            Layout.fillWidth:true
            spacing:4
            Chip {text:"Pair in KDE Connect";onClicked:deskHub.open("pair")}
            Chip {text:"Refresh";enabled:deskHub.unlocked && !deskHub.busy;onClicked:deskHub.inspect()}
        }
        Description {visible:!deskHub.unlocked;text:"Device controls require a verified unlocked session."}
    }
    Repeater {
        model:!root.events&&deskHub.unlocked?deskHub.rows:[]
        delegate:Card {
            id: device
            required property var modelData
            property string file:""
            Title {text:device.modelData.name+" · "+(device.modelData.online?"Online":"Offline");Layout.fillWidth:true;wrapMode:Text.Wrap}
            Description {text:device.modelData.id}
            Description {text:device.modelData.charge+"% battery";visible:device.modelData.charge!==undefined}
            Description {text:device.modelData.count+" phone notifications";visible:device.modelData.count!==undefined}
            Flow {
                enabled:!deskHub.busy
                Layout.fillWidth:true
                spacing:4
                Repeater {
                    model:[["ping","Ping"],["findmyphone","Ring"],["clipboard","Send clipboard"]]
                    delegate:ConfirmChip {
                        required property var modelData
                        visible:!!device.modelData[modelData[0]]
                        label:modelData[1]
                        onConfirmed:deskHub.inspect(modelData[0],device.modelData.id)
                    }
                }
                Chip {visible:!!device.modelData.share;text:"Choose file";onClicked:device.file=deskHub.choose("file")}
            }
            Description {visible:!!device.file;text:device.file}
            ConfirmChip {visible:!!device.file;label:"Send file";onConfirmed:{deskHub.inspect("share",device.modelData.id,device.file);device.file=""}}
        }
    }
}

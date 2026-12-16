import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
ColumnLayout {
    id: launcher
    property int cursor: 0
    property string confirmed: ""
    readonly property var response:shell.studio.result
    readonly property bool reserved:isProvider(input.text)
    function isProvider(value){
        const text=value.replace(/^\s+/,"").toLowerCase(),enabled=shell.studio.providers
        return [["=","math"],["f ","files"],["b ","bookmarks"],["? ","web"],[":","emoji"],["clip","clipboard"],["! ","developer"]].some(p=>(p[0]==="clip"?text.trim()==="clip":text.startsWith(p[0]))&&enabled.includes(p[1]))
    }
    property int revision: 0
    readonly property var favorites: shell.state.config.services.favorites
    readonly property var entries: {
        if(reserved)return response.rows||[]
        const query=input.text.trim().toLowerCase()
        const commands=shell.actionIds.filter(id=>id.includes(query.replace(/^>/,"").trim())).map(id=>({id:id,name:id+((shell.state.config.shortcuts[id]||[]).length?"   ·   "+shell.state.config.shortcuts[id].join(", "):""),action:true}))
        if(query.startsWith(">"))return commands
        const workspaces=shell.desks.list.filter(d=>query && d.name.toLowerCase().includes(query)).map(d=>({id:d.id,name:"Workspace · "+d.name,desk:true}))
        return revision>=0?shell.launcher.find(query).concat(workspaces,query?commands:[]):[]
    }
    function execute(row,action=""){
        if(!row)return
        if(row.op){
            if(row.op==="clipboard"){shell.services.native("clipboard");return}
            if(row.op==="developer" && confirmed!==row.id){confirmed=row.id;reset.restart();return}
            confirmed=""
            if(shell.studio.execute(cursor))shell.dashboard.dismiss()
        }else if(row.action){
            if(row.id==="shell.disable" && !confirmStop){confirmStop=true;return}
            shell.dashboard.dismiss()
            const result=shell.action(row.id)
            if(result.startsWith("error"))shell.section("shortcuts")
        }else if(row.desk){
            shell.desks.perform("switch",row.id)
            shell.dashboard.dismiss()
        }else if(shell.launcher.launch(row.id,action))shell.dashboard.dismiss()
    }
    Timer {id:reset;interval:4000;onTriggered:launcher.confirmed=""}
    onCursorChanged:confirmed=""
    property bool confirmStop: false
    Connections {target: shell.launcher; function onChanged(){launcher.revision++}}
    Component.onCompleted: input.forceActiveFocus()
    EntryField {
        id: input
        objectName: "launch-query"
        placeholderText: qsTr("Apps, categories or > actions")
        maximumLength: 96
        focus: true
        onTextChanged: {launcher.cursor=0;launcher.confirmStop=false;launcher.confirmed="";shell.studio.query(launcher.isProvider(text)?text:"")}
        Keys.onDownPressed: launcher.cursor=Math.min(launcher.cursor+1,Math.max(0,launcher.entries.length-1))
        Keys.onUpPressed: launcher.cursor=Math.max(0,launcher.cursor-1)
        onAccepted: launcher.execute(launcher.entries[launcher.cursor])
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Chip {text:qsTr("Providers");onClicked:{shell.dashboard.dismiss();shell.section("launcher providers")}}
        Repeater {
            model: [["krunner","KRunner"],["clipboard","Klipper"],["overview","Overview"],["emoji","Emoji"],["settings","System settings"]]
            delegate: Chip {
                required property var modelData
                text: modelData[1]
                onClicked: shell.services.native(modelData[0])
            }
        }
    }
    Description { text: shell.launcher.status || shell.services.status || shell.error; visible: !!text }
    Description {visible:!!launcher.confirmed; text:qsTr("Select again to run %1 in Konsole").arg(launcher.confirmed)}
    Description {visible:launcher.reserved&&!launcher.entries.length; text:qsTr("No result yet. Check the prefix, folder or saved provider settings.")}
    Description { visible: launcher.confirmStop; text: qsTr("Select shell.disable again to quit.") }
    Description { visible: !launcher.reserved && !launcher.entries.length && !shell.launcher.status; text: qsTr("No matches. Try KRunner or type > to see commands.") }
    ListView {
        id: results
        Layout.fillWidth: true
        implicitHeight: Math.min(contentHeight,Math.max(144,launcher.Window.window.height-330))
        clip: true
        model: launcher.entries
        currentIndex: launcher.cursor
        onCurrentIndexChanged: positionViewAtIndex(currentIndex,ListView.Contain)
        delegate: RowLayout {
            id: app
            required property var modelData
            required property int index
            width: results.width
            height: 44
            ToolButton {
                visible: !!app.modelData.icon && shell.dock.hasIcon(app.modelData.icon)
                icon.name: app.modelData.icon || ""
                icon.color: "transparent"
                Accessible.name: app.modelData.name
                onClicked: { launcher.cursor=app.index; launcher.execute(app.modelData) }
            }
            Chip {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: app.modelData.name
                hint: app.modelData.op ? app.modelData.name+" "+app.modelData.id : app.modelData.id
                prominent: app.index===launcher.cursor
                onActiveFocusChanged: if(activeFocus)launcher.cursor=app.index
                onClicked: { launcher.cursor=app.index; launcher.execute(app.modelData) }
            }
            Chip {
                visible: !!app.modelData.actions?.length
                text: "…"
                hint: qsTr("Show app actions")
                onClicked: launcher.cursor=app.index
            }
            Chip {
                visible: !app.modelData.op && !app.modelData.action && !app.modelData.desk
                selected: launcher.favorites.includes(app.modelData.id)
                onActiveFocusChanged: if(activeFocus)launcher.cursor=app.index
                text: selected?"★":"☆"
                hint: selected?qsTr("Remove favorite"):qsTr("Save favorite")
                onClicked: shell.favorite(app.modelData.id)
            }
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: launcher.entries[launcher.cursor]?.actions || []
            delegate: Chip {
                required property var modelData
                text: modelData.name
                width: Math.min(implicitWidth,parent.width)
                onClicked: launcher.execute(launcher.entries[launcher.cursor],modelData.id)
            }
        }
    }
}

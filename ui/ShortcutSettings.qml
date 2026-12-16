import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Card {
    id: keysCard
    required property var editor
    visible: editor.matches("keyboard shortcuts hotkeys bindings settings open workspaces dock toggle import export")
    Title { text: qsTr("Global shortcuts") }
    Description {
        text: qsTr("Casandra · Session-wide · Unbound by default. Select a slot and press a combination. Escape cancels capture. Changes require confirmation. Preview only validates them.")
    }
    function bindKey(id,index,key,reset){
        let bindings=JSON.parse(JSON.stringify(editor.cfg.shortcuts))
        let keys=reset?[]:(bindings[id]||[])
        if(key)keys[index]=key
        else keys.splice(index,1)
        if(keys.length)bindings[id]=keys
        else delete bindings[id]
        keysCard.report=""
        editor.edit("shortcuts",bindings)
    }
    property string report: ""
    Repeater {
        model: ["settings.open","workspaces.open","dock.toggle","wallpaper.open","wallpaper.next","wallpaper.previous","motion.open","motion.toggle","dashboard.toggle","media.toggle","controls.toggle","notifications.toggle","launcher.toggle","accounts.open","communications.open","projects.open","study.open","widgets.open","providers.open"]
        delegate: ColumnLayout {
            id: binding
            enabled: ["controls.toggle","notifications.toggle","launcher.toggle"].includes(modelData) ?
                         editor.cfg.dashboard.enabled && shell.extraTabs.includes(modelData.split(".")[0]) :
                     modelData === "media.toggle" ? editor.cfg.dashboard.enabled && editor.cfg.media.enabled && !shell.state.readOnly :
                     modelData === "dashboard.toggle" ? editor.cfg.dashboard.enabled :
                     !modelData.startsWith("wallpaper.") || (editor.cfg.picker !== "off" && !shell.state.readOnly)
            required property string modelData
            readonly property var keys: editor.cfg.shortcuts[modelData] || []
            Layout.fillWidth: true
            RowLayout {
                Title { text: ({"settings.open":"Open settings","workspaces.open":"Show workspaces","dock.toggle":"Toggle dock","wallpaper.open":"Open wallpaper picker","wallpaper.next":"Next in playlist","wallpaper.previous":"Previous in playlist","motion.open":"Motion editor","motion.toggle":"Pause motion","dashboard.toggle":"Dashboard","media.toggle":"Media drawer","controls.toggle":"Controls","launcher.toggle":"Launcher","accounts.open":"Accounts","communications.open":"Communications","projects.open":"Developer projects","study.open":"Study timer","widgets.open":"Widget editor","providers.open":"Launcher providers","notifications.toggle":"Inbox"})[binding.modelData]; font.pixelSize: 14 }
                Item { Layout.fillWidth: true }
                Chip { text: qsTr("Test"); onClicked: keysCard.report=shell.action(binding.modelData) }
                Chip { text: qsTr("Reset"); onClicked: keysCard.bindKey(binding.modelData,0,"",true) }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: 2
                    delegate: Row {
                        required property int index
                        spacing: 2
                        Chip {
                            id: recorder
                                objectName: binding.modelData+"-"+index
                            property bool listening: false
                            enabled: index===0||binding.keys.length>0
                            width: 128
                            property string feedback: ""
                            text: listening?(feedback||"Press keys…"):binding.keys[index]||(index?"Alternate":"Primary")
                            hint: text
                            selected: listening
                            onClicked: {forceActiveFocus();feedback="";listening=true;editor.recording=true}
                            onActiveFocusChanged: if(!activeFocus && listening){listening=false;editor.recording=false}
                            Keys.onPressed: event=>{
                                if(!listening)return
                                event.accepted=true
                                const key=shell.keys.capture(event.key,event.modifiers)
                                if(!key) feedback=[event.modifiers&Qt.MetaModifier?"Meta":"",event.modifiers&Qt.ControlModifier?"Ctrl":"",event.modifiers&Qt.AltModifier?"Alt":"",event.modifiers&Qt.ShiftModifier?"Shift":""].filter(Boolean).join("+")
                                if(event.key===Qt.Key_Escape||key){
                                    listening=false
                                    editor.recording=false
                                    if(key)keysCard.bindKey(binding.modelData,index,key,false)
                                }
                            }
                        }
                        Chip { text: "×"; hint: qsTr("Clear binding"); width: 26; visible: !!binding.keys[index]; onClicked: keysCard.bindKey(binding.modelData,index,"",false) }
                    }
                }
            }
        }
    }
    Description { text: keysCard.report; visible: text.length>0 }
    EntryField {
        id: transfer
        Layout.fillWidth: true
        placeholderText: qsTr("Paste or copy shortcut JSON")
        Accessible.name: placeholderText
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Chip { text: qsTr("Check"); onClicked: keysCard.report=shell.keys.check(editor.cfg.shortcuts)||"No conflict detected" }
        Chip { text: qsTr("Export"); onClicked: {transfer.text=shell.keys.exportKeys(editor.cfg.shortcuts);transfer.forceActiveFocus();transfer.selectAll()} }
        Chip {
            text: qsTr("Import")
            onClicked: {
                const result=shell.keys.importKeys(transfer.text)
                keysCard.report=result.error||"Imported for review"
                if(result.bindings)editor.edit("shortcuts",result.bindings)
            }
        }
    }
}

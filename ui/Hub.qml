import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    LayoutMirroring.enabled: shell.rightToLeft
    LayoutMirroring.childrenInherit: true
    id: root
    ShellColors { id: colors }
    color: colors.canvas
    readonly property var sections: [
        {label:qsTr("Accounts & Integrations"), ids:["github","spotify","calendar","mail","whatsapp","telegram","discord"]},
        {label:qsTr("Communications"), ids:["events","phone"]},
        {label:qsTr("Developer"), ids:["projects","codeforces"]},
        {label:qsTr("Study"), ids:["tasks","notes","timer"]}
    ]
    readonly property var names: ({github:"GitHub",spotify:"Spotify",calendar:"Calendar",mail:"Gmail",
        whatsapp:"WhatsApp",telegram:"Telegram",discord:"Discord",events:"Events",phone:"KDE Connect",
        projects:"Projects",codeforces:"Codeforces",tasks:"Tasks",notes:"Notes",timer:"Focus timer"})
    readonly property string page: deskHub.page
    readonly property int group: Math.max(0,sections.findIndex(s=>s.ids.includes(page)))
    readonly property bool off: (deskHub.data.disabled || []).includes(page)
    Shortcut { sequence:"Escape"; onActivated: root.Window.window.close() }
    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged() {
            const item = root.Window.window.activeFocusItem
            if (!item || !scroll.contentItem) return
            let parent = item.parent
            while (parent && parent !== scroll.contentItem) parent = parent.parent
            if (!parent) return
            const y = item.mapToItem(scroll,0,0).y;
            (scroll.contentItem as Flickable).contentY += y < 0 ? y : Math.max(0,y+item.height-scroll.availableHeight)
        }
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: colors.gap
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Repeater {
                model: root.sections
                delegate: Chip {
                    required property var modelData
                    required property int index
                    text: modelData.label
                    enabled: !deskHub.account.saving
                    prominent: root.group===index
                    onClicked: deskHub.show(modelData.ids[0])
                }
            }
        }
        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                width: scroll.availableWidth
                spacing: colors.gap
                Flow {
                    Layout.fillWidth: true
                    spacing: 4
                    Repeater {
                        model: root.sections[root.group].ids
                        delegate: Chip {
                            required property string modelData
                            text: root.names[modelData]
                            enabled: !deskHub.account.saving
                            prominent: root.page===modelData
                            onClicked: deskHub.show(modelData)
                        }
                    }
                }
                RowLayout {
                    Title { Layout.fillWidth:true; text: root.names[root.page] || ""; font.pixelSize: 22 }
                    Chip {
                        text: root.off?"Enable":"Disable"
                        enabled: !deskHub.busy && !deskHub.account.saving
                        onClicked: deskHub.edit("toggle",root.page)
                    }
                }
                Description { visible: !!text; text: deskHub.status }
                Description { visible: root.off; text:qsTr("Disabled. Saved data stays local. Enable to manage or remove it.") }
                Loader {
                    id: panel
                    objectName: "hub-content"
                    Layout.fillWidth:true
                    active: !!root.page && !!deskHub.data.disabled && !root.off
                    source: root.group===1?"Communications.qml":root.group===0 || root.page==="codeforces"?"AccountPage.qml":"LocalPage.qml"
                    onLoaded: (scroll.contentItem as Flickable).contentY=0
                    Connections {
                        target: deskHub
                        function onPageChanged(){
                            panel.active=false
                            panel.active=Qt.binding(()=>!!root.page && !!deskHub.data.disabled && !root.off);
                            (scroll.contentItem as Flickable).contentY=0
                        }
                    }
                }
            }
        }
    }
}

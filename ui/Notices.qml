import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: inbox
    spacing: 10
    readonly property var records: {
        const groups=new Map(), query=search.text.trim().toLowerCase()
        for (const event of shell.notices.items){
            if(![event.app,event.title,event.body].join(" ").toLowerCase().includes(query))continue
            if(!groups.has(event.app))groups.set(event.app,[])
            groups.get(event.app).push(event)
        }
        let ordered=[]
        for (const group of groups.values()) ordered=ordered.concat(group)
        return ordered
    }
    Title { text: "Inbox  ·  "+inbox.records.length }
    Description { text: shell.notices.status }
    Description { text: shell.services.rows.length ? shell.services.rows[0].detail : "" }
    Description { text: shell.services.status; visible: !!text }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Chip { text: "Toggle Plasma DND"; onClicked: shell.services.native("dnd") }
        Chip { text: "Plasma settings"; onClicked: shell.services.native("notifications") }
        Chip { text: "History settings"; onClicked: {shell.dashboard.dismiss();shell.section("history")} }
    }
    EntryField { id: search; placeholderText: "Search local notifications" }
    Chip {
        id: clearHistory
        visible: shell.notices.items.length>0
        text: selected?"Confirm clear all":"Clear local history"
        Timer { id: reset; interval: 4000; onTriggered: clearHistory.selected=false }
        onClicked: {
            if(selected){shell.notices.forget(0);selected=false}
            else {selected=true;reset.restart()}
        }
    }
    Repeater {
        model: inbox.records
        delegate: Card {
            id: eventCard
            required property var modelData
            required property int index
            Description { text: eventCard.modelData.app; visible: eventCard.index===0 || inbox.records[eventCard.index-1]?.app!==text }
            Title { Layout.fillWidth: true; wrapMode: Text.Wrap; text: eventCard.modelData.title }
            Description { text: eventCard.modelData.body; visible: !!text }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: eventCard.modelData.choices
                    delegate: Chip {
                        required property var modelData
                        width: Math.min(implicitWidth,parent.width)
                        text: modelData.label
                        onClicked: shell.notices.invoke(eventCard.modelData.id,modelData.key)
                    }
                }
                Chip { text: "Dismiss locally"; onClicked: shell.notices.forget(eventCard.modelData.id) }
            }
        }
    }
}

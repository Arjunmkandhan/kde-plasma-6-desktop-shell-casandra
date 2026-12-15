import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
ColumnLayout {
    id: mixer
    Layout.fillWidth: true
    Description { text: shell.sound.status; visible: !!text }
    Repeater {
        model: shell.sound.rows
        delegate: Card {
            id: item
            required property var modelData
            Description { text: ({sink:"Output",source:"Input",stream:"Playback"})[item.modelData.kind]+(item.modelData.default?" · default":"") }
            Title { Layout.fillWidth: true; elide: Text.ElideRight; text: item.modelData.label }
            RowLayout {
                Slider {
                    Layout.fillWidth: true
                    from: 0; to: 100; stepSize: 1; value: item.modelData.volume
                    Accessible.name: item.modelData.label+" volume"
                    onPressedChanged: if(!pressed) shell.sound.apply(item.modelData.key,"volume",Math.round(value))
                    onMoved: if(!pressed)shell.sound.apply(item.modelData.key,"volume",Math.round(value))
                }
                Title { text: item.modelData.volume+"%" }
                Chip { text: item.modelData.mute?"Unmute":"Mute"; onClicked: shell.sound.apply(item.modelData.key,"mute") }
            }
            Chip { visible: item.modelData.kind!=="stream" && !item.modelData.default; text: "Make default"; onClicked: shell.sound.apply(item.modelData.key,"default") }
            Flow {
                visible: item.modelData.kind==="stream"
                Layout.fillWidth: true
                spacing: 5
                Repeater {
                    model: item.modelData.kind==="stream"?shell.sound.rows.filter(r=>r.kind==="sink"):[]
                    delegate: Chip {
                        required property var modelData
                        text: modelData.label
                        width: Math.min(implicitWidth,parent.width)
                        prominent: item.modelData.sink===modelData.index
                        onClicked: shell.sound.apply(item.modelData.key,modelData.key)
                    }
                }
            }
        }
    }
}

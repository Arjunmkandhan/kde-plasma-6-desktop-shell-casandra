import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: panel
    readonly property var backend: shell.services
    readonly property var labels: ({audio:"Audio",network:"Network",bluetooth:"Bluetooth",display:"Display",power:"Power",privacy:"Privacy",metrics:"Performance"})
    readonly property string page: shell.dashboard.page==="metrics"?"metrics":shell.controlPage
    readonly property var disabled: shell.state.config.services.disabled
    spacing: 10
    Flow {
        visible: panel.page!=="metrics"
        Layout.fillWidth: true
        spacing: 5
        Repeater {
            model: Object.keys(panel.labels).filter(k=>k!=="metrics"&&!panel.disabled.includes(k))
            delegate: Chip {
                required property string modelData
                text: panel.labels[modelData]
                prominent: modelData===panel.page
                onClicked: shell.chooseControl(modelData)
            }
        }
    }
    RowLayout {
        Title { text: panel.labels[panel.page]||"" }
        Item { Layout.fillWidth: true }
        Chip { text: "Refresh"; visible: panel.page!=="audio" && panel.page!=="privacy"; enabled: !panel.backend.busy; onClicked: panel.backend.refresh() }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Chip { text: "Plasma settings"; visible: !["metrics","privacy"].includes(panel.page); onClicked: panel.backend.native(panel.page) }
        Chip { text: "Pair device"; visible: panel.page==="bluetooth"; onClicked: panel.backend.native("pair") }
        Chip { text: "Night light"; visible: panel.page==="display"; onClicked: panel.backend.native("night") }
        Chip { text: "Spectacle"; visible: panel.page==="privacy"; onClicked: panel.backend.native("spectacle") }
        Chip { text: "Portal screenshot"; visible: panel.page==="privacy"; onClicked: panel.backend.native("screenshot") }
        Chip { text: "Sampling settings"; visible: panel.page==="metrics"; onClicked: { shell.dashboard.dismiss(); shell.section("performance") } }
    }
    Description { text: panel.backend.status; visible: !!text }
    Loader { active: panel.page==="audio"; Layout.fillWidth: true; sourceComponent: Component { Mixer {} } }
    Repeater {
        model: panel.page==="metrics"?panel.backend.rows:[]
        delegate: RowLayout {
            required property var modelData
            Layout.fillWidth: true
            Description { text: parent.modelData.label }
            Title { text: parent.modelData.detail; font.pixelSize: 13; Layout.maximumWidth: panel.width*.63; wrapMode: Text.Wrap }
        }
    }
    Repeater {
        model: panel.page==="metrics"?[]:panel.backend.rows
        delegate: Card {
            id: item
            required property var modelData
            Title { Layout.fillWidth: true; text: item.modelData.label; wrapMode: Text.Wrap }
            Description { text: item.modelData.detail || "" }
            Slider {
                visible: item.modelData.set!==undefined
                enabled: visible && !panel.backend.busy
                Layout.fillWidth: true
                Accessible.name: item.modelData.label+" brightness"
                from: 0; to: 100; stepSize: 1; value: item.modelData.level || 0
                onPressedChanged: if(!pressed && enabled) panel.backend.run(item.modelData.set,Math.round(value))
                onMoved: if(!pressed && enabled) panel.backend.run(item.modelData.set,Math.round(value))
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                Repeater {
                    model: item.modelData.actions || []
                    delegate: Chip {
                        required property var modelData
                        id: operation
                        property bool armed: false
                        enabled: !panel.backend.busy
                        prominent: armed
                        text: (armed?"Confirm ":"")+modelData.label
                        Timer {id: cancel; interval: 4000; onTriggered: operation.armed=false}
                        onClicked: {
                            if(modelData.confirm&&!armed){armed=true;cancel.restart()}
                            else {armed=false;panel.backend.run(modelData.command)}
                        }
                    }
                }
            }
        }
    }
}

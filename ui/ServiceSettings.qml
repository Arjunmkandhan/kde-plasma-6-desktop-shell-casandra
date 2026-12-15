import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
Card {
    id: root
    required property var editor
    readonly property var prefs: editor.cfg.services
    readonly property var labels: ({art:"Artwork",audio:"Audio",network:"Network",bluetooth:"Bluetooth",display:"Display",power:"Power",privacy:"Privacy",metrics:"Performance",notifications:"Inbox",launcher:"Launcher"})
    function update(key,value) {editor.edit("services",Object.assign({},prefs,{[key]:value}))}
    visible: editor.matches("services artwork audio mixer spectrum output visualizer network bluetooth display night light brightness power privacy performance sensors gpu notifications inbox history launcher favorites lyrics mascot")
    enabled: !shell.state.readOnly
    Title { text: "Desktop services"; objectName: "services-title" }
    Description { text: "Select the modules to show. Optional access begins after Save. Switch off to stop immediately." }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Repeater {
            model: Object.keys(root.labels)
            delegate: Chip {
                required property string modelData
                text: root.labels[modelData]
                prominent: !root.prefs.disabled.includes(modelData)
                onClicked: root.update("disabled",prominent ? root.prefs.disabled.concat([modelData]) : root.prefs.disabled.filter(k=>k!==modelData))
            }
        }
    }
    Title { text: "Output visualizer" }
    Description { text: "Captures the default output monitor during visible playback. This includes other apps. No audio is saved. Requires Audio, Media and a verified unlocked session." }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: ["off","linear","circle","wave"]
            delegate: Chip {
                required property string modelData
                text: modelData
                prominent: root.prefs.spectrum===modelData
                onClicked: root.update("spectrum",modelData)
            }
        }
    }
    Repeater {
        model: [
            ["remote_art","Download covers from approved Spotify and Google image hosts. Requests reveal your IP and the cover URL."],
            ["lyrics","Read your authorized plain-text lyrics in the Casandra lyrics folder."],
            ["mascot","Show the little radio when no cover is available."],
            ["history","Receive new Plasma notifications, including private text, in memory. Clear on lock. No disk history."],
            ["sensors","Read supported CPU temperature sensors."],
            ["gpu","Read available counters only for GPUs reporting active power state."]]
        delegate: RowLayout {
            required property var modelData
            Description { text: parent.modelData[1] }
            Chip {
                text: prominent ? "On" : "Off"
                prominent: root.prefs[parent.modelData[0]]
                onClicked: root.update(parent.modelData[0],!prominent)
            }
        }
    }
    RowLayout {
        Description { text: "History limit · "+root.prefs.retention+" min" }
        Slider { from: 1; to: 120; stepSize: 1; value: root.prefs.retention; Accessible.name: "History minutes"; onMoved: root.update("retention",Math.round(value)) }
    }
    RowLayout {
        Description { text: "Sample every "+root.prefs.interval+" s" }
        Slider { from: 1; to: 10; stepSize: 1; value: root.prefs.interval; Accessible.name: "Sample interval"; onMoved: root.update("interval",Math.round(value)) }
    }
}

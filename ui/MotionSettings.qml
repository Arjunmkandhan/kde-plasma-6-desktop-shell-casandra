import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Card {
    id: card
    required property var editor
    visible: editor.matches("motion animations performance duration speed easing intensity transitions effects reduce quality efficient balanced full")
    readonly property var prefs: editor.cfg.motion
    function change(key, value) {
        editor.edit("motion", Object.assign({}, prefs, {[key]: value}))
    }
    RowLayout {
        Title { text: "Motion" }
        Item { Layout.fillWidth: true }
        Chip {
            objectName: "reduce-motion"
            text: "Reduce motion"
            selected: editor.cfg.reduced_motion
            onClicked: editor.edit("reduced_motion", !selected)
        }
    }
    Chip {
        visible: shell.motionPaused
        text: "Resume session motion"
        onClicked: shell.action("motion.toggle")
    }
    Rectangle {
        id: sample
        Layout.fillWidth: true
        implicitHeight: 64
        color: card.colors.tint
        radius: Math.min(card.colors.radius, 22)
        property bool expanded: false
        property real amount: expanded ? 1 : 0
        Behavior on amount {
            NumberAnimation { duration: motionTokens.panels; easing.type: motionTokens.movement }
        }
        Rectangle {
            id: pill
            objectName: "motion-pill"
            anchors.verticalCenter: parent.verticalCenter
            height: 40
            readonly property real position: Math.max(0, Math.min(1, sample.amount))
            x: 12 + (sample.width - width - 24) * position
            width: 40 + (Math.min(120 + 80 * motionTokens.intensity, sample.width/2) - 40) * position
            radius: 20 - 12 * position
            color: card.colors.accent
            Text {
                anchors.centerIn: parent
                text: pill.width > 100 ? "Replay" : "›"
                color: card.colors.surface
                font.pixelSize: card.colors.fontSize
            }
        }
        Text {
            text: "Try motion"
            opacity: Math.max(0,1 - Math.abs(sample.amount - (sample.expanded ? 1 : 0))*4)
            color: card.colors.text
            font.pixelSize: card.colors.fontSize
            anchors.verticalCenter: parent.verticalCenter
            x: sample.expanded ? 25 : sample.width - width - 25
        }
        AbstractButton {
            id: motionButton
            objectName: "try-motion"
            anchors.fill: parent
            Accessible.name: "Preview motion"
            background: Rectangle { color: "transparent"; radius: sample.radius; border.width: motionButton.visualFocus ? 2 : 0; border.color: card.colors.accent }
            onClicked: sample.expanded = !sample.expanded
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: ["efficient","balanced","full"]
            delegate: Chip {
                required property string modelData
                text: modelData[0].toUpperCase() + modelData.slice(1)
                prominent: card.prefs.quality === modelData
                onClicked: card.change("quality",modelData)
            }
        }
    }
    Description {
        text: motionTokens.reduced ? "Transitions are off. Controls still respond immediately." :
              motionTokens.efficient ? "Short indicator transitions only. Panels, hover effects and colors update immediately." :
              motionTokens.full ? "Full adds press ripples and staggered entrances. Glass uses translucency without desktop capture." :
              "Balanced uses short fades and movement without extra layers."
    }
    Repeater {
        model: [["duration","Duration",60,600,5],["intensity","Intensity",0,100,1]]
        delegate: RowLayout {
            required property var modelData
            Description { text: modelData[1] + "  " + card.prefs[modelData[0]] + (modelData[0] === "duration" ? " ms" : "%") }
            Slider {
                Accessible.name: modelData[1]
                Layout.preferredWidth: 140
                from: modelData[2]; to: modelData[3]; stepSize: modelData[4]
                value: card.prefs[modelData[0]]
                onMoved: card.change(modelData[0], Math.round(value))
            }
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: ["smooth","spring","linear"]
            delegate: Chip {
                required property string modelData
                text: modelData[0].toUpperCase()+modelData.slice(1)
                selected: card.prefs.easing === modelData
                onClicked: card.change("easing",modelData)
            }
        }
    }
    Title { text: "Animate" }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: ["panels","indicators","controls","dock","colors"]
            delegate: Chip {
                required property string modelData
                text: modelData[0].toUpperCase()+modelData.slice(1)
                selected: card.prefs[modelData]
                onClicked: card.change(modelData,!selected)
            }
        }
    }
}

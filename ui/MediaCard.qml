import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Card {
    id: card
    readonly property var media: shell.media
    readonly property var player: media.current
    readonly property bool can: !!player.CanControl
    readonly property bool playing: player.PlaybackStatus === "Playing"
    property string error: ""
    readonly property string activeId: player.id || ""
    onActiveIdChanged: error=""
    function send(id,value=0,track="") {
        const result=media.control(id,value,track)
        error=result.startsWith("error") ? result : ""
    }
    function time(us) {
        const total=Math.max(0,Math.floor(us/1000000))
        return Math.floor(total/60)+":"+(total%60).toString().padStart(2,"0")
    }
    RowLayout {
        ToolButton {
            visible: !!card.player.icon
            icon.name: card.player.icon || ""
            icon.color: "transparent"
            display: AbstractButton.IconOnly
            Accessible.name: qsTr("Media settings")
            onClicked: { shell.dashboard.dismiss(); shell.section("media") }
        }
        Title { text: qsTr("Now playing") }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        visible: card.media.players.length>0
        Chip { text: qsTr("Auto"); selected: !card.media.selection; onClicked: card.media.select("") }
        Repeater {
            model: card.media.players
            delegate: Chip {
                required property var modelData
                width: Math.min(implicitWidth,parent.width)
                text: modelData.name
                hint: modelData.id
                prominent: card.player.id===modelData.id
                onClicked: card.media.select(modelData.id)
            }
        }
    }
    Description { text: card.error || card.media.status; visible: !!text }
    ColumnLayout {
        visible: !!card.player.id
        Layout.fillWidth: true
        spacing: 10
        NowPlaying {}
        Title {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
            font.pixelSize: 23
            text: card.player.title || card.player.PlaybackStatus || "Track details unavailable"
        }
        Description { text: [card.player.artist,card.player.album].filter(Boolean).join("   ·   "); visible: !!text }
        Slider {
            id: seek
            Layout.fillWidth: true
            Accessible.name: qsTr("Seek in current track")
            property string capturedTrack: ""
            property string capturedPlayer: ""
            property bool dragging: false
            property real destination: 0
            enabled: card.can && !!card.player.CanSeek && !!card.player.track && card.player.length>0
            visible: card.player.length>0
            Binding on value {
                when: !seek.pressed
                value: card.player.length>0 ? card.media.position/card.player.length : 0
                restoreMode: Binding.RestoreNone
            }
            onPressedChanged: {
                if (pressed) {
                    capturedTrack=card.player.track || ""
                    capturedPlayer=card.player.id || ""
                    destination=value
                    dragging=true
                } else if (dragging) {
                    dragging=false
                    if (enabled && capturedPlayer===card.player.id && capturedTrack===card.player.track)
                        card.send("seek",destination,capturedTrack)
                }
            }
            onMoved: {
                if (pressed) destination=value
                else if (enabled) card.send("seek",value,card.player.track)
            }
        }
        RowLayout {
            Description { text: card.player.Position===undefined ? "—" : card.time(card.media.position) }
            Description { text: card.player.PlaybackStatus || ""; horizontalAlignment: Text.AlignHCenter }
            Description { text: card.player.length>0 && card.player.Position!==undefined ? "−"+card.time(card.player.length-card.media.position) : "—"; horizontalAlignment: Text.AlignRight }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Chip { text: qsTr("Previous"); enabled: card.can && !!card.player.CanGoPrevious; onClicked: card.send("previous") }
            Chip {
                text: card.playing ? "Pause" : "Play"
                prominent: true
                enabled: card.can && !!(card.playing ? card.player.CanPause : card.player.CanPlay)
                onClicked: card.send("play_pause")
            }
            Chip { text: qsTr("Next"); enabled: card.can && !!card.player.CanGoNext; onClicked: card.send("next") }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Chip { text: qsTr("Shuffle"); selected: !!card.player.Shuffle; enabled: card.can && card.player.Shuffle!==undefined; onClicked: card.send("shuffle") }
            Chip { text: "Repeat · "+(card.player.LoopStatus || "—"); enabled: card.can && !!card.player.LoopStatus; onClicked: card.send("repeat") }
        }
        RowLayout {
            visible: card.player.Volume!==undefined
            Description { text: qsTr("Player volume") }
            Slider {
                Layout.preferredWidth: 140
                Accessible.name: qsTr("Player volume")
                enabled: card.can
                value: Math.min(1,card.player.Volume || 0)
                property string capturedPlayer: ""
                onPressedChanged: {
                    if (pressed) capturedPlayer=card.player.id || ""
                    else if (enabled && capturedPlayer && capturedPlayer===card.player.id) card.send("volume",value)
                }
                onMoved: if (!pressed && enabled) card.send("volume",value)
            }
        }
    }
    Chip { text: qsTr("Media settings"); onClicked: { shell.dashboard.dismiss(); shell.section("media") } }
}

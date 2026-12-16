import QtQuick

Rectangle {
    id: tile
    required property var manifest
    property bool compact: false
    property bool highlighted: false
    readonly property string kind: manifest.kind
    readonly property string value: {
        switch (kind) {
        case "clock":
            return Qt.formatTime(shell.now, shell.state.config.military ? "HH:mm" : "h:mm AP");
        case "calendar":
            return Qt.locale().toString(shell.now, "ddd, d MMM");
        case "media":
            return shell.media.current.title || shell.media.current.PlaybackStatus || qsTr("No player");
        case "weather":
            return shell.weather.current.condition ? Math.round(shell.weather.current.temperature) + " °C · " + shell.weather.current.condition : qsTr("Weather unavailable");
        case "memory":
            return shell.studio.memory || qsTr("RAM free");
        default:
            return manifest.text || "";
        }
    }
    ShellColors {
        id: ink
    }
    color: ink.surface
    radius: Math.min(ink.radius, height / 4)
    border.width: highlighted ? 2 : 1
    border.color: highlighted ? ink.accent : ink.line
    clip: true
    Accessible.role: Accessible.StaticText
    Accessible.name: manifest.title + " " + value
    Column {
        anchors.centerIn: parent
        width: Math.max(0, parent.width - (tile.compact ? 10 : 24))
        spacing: 3
        Text {
            width: parent.width
            text: tile.manifest.title
            textFormat: Text.PlainText
            color: tile.highlighted ? ink.accent : ink.muted
            font.pixelSize: tile.compact ? 12 : ink.fontSize
            elide: Text.ElideRight
        }
        Text {
            visible: tile.height > (tile.compact ? 43 : 62)
            width: parent.width
            text: tile.value
            textFormat: Text.PlainText
            color: ink.text
            font.pixelSize: tile.compact ? 13 : Math.min(tile.kind === "clock" ? 38 : 20, Math.floor(tile.height / 3))
            font.weight: Font.DemiBold
            wrapMode: Text.Wrap
            maximumLineCount: tile.compact ? 1 : Math.max(1, Math.floor((tile.height - 40) / (font.pixelSize * 1.35)))
            elide: Text.ElideRight
        }
    }
}

import QtQuick

Item {
    id: panel
    required property var cards
    required property point origin
    Repeater {
        model: panel.cards
        delegate: BoardTile {
            required property var modelData
            manifest: modelData.manifest
            x: modelData.area.x - panel.origin.x + 4
            y: modelData.area.y - panel.origin.y + 4
            width: Math.max(1, modelData.area.width - 8)
            height: Math.max(1, modelData.area.height - 8)
        }
    }
}

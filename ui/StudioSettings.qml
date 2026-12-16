import QtQuick
import QtQuick.Layouts

Card {
    id: card
    required property var editor
    readonly property bool widgets: editor.matches("desktop widgets plugins extensions manifest permissions layouts profiles screen battery ac rule clock calendar media memory label")
    readonly property bool providers: editor.matches("launcher providers search folder files exclusions calculator conversion web bookmarks clipboard klipper emoji developer actions ssh docker containers history")
    property string expanded: ""
    visible: widgets || providers
    enabled: !shell.state.readOnly
    Title {
        text: qsTr("Widgets and search")
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Chip {
            visible: card.widgets
            text: qsTr("Desktop widgets")
            prominent: card.expanded === "widgets"
            onClicked: card.expanded = prominent ? "" : "widgets"
        }
        Chip {
            visible: card.providers
            text: qsTr("Launcher providers")
            prominent: card.expanded === "providers"
            onClicked: card.expanded = prominent ? "" : "providers"
        }
    }
    Connections {
        target: card.editor
        function onFilterChanged() {
            const term = card.editor.filter.trim().toLowerCase();
            if (term === "desktop widgets" || term === "launcher providers")
                card.expanded = term === "desktop widgets" ? "widgets" : "providers";
        }
    }
    Loader {
        Layout.fillWidth: true
        active: card.visible && card.enabled && (card.expanded === "widgets" ? card.widgets : card.expanded === "providers" && card.providers)
        sourceComponent: card.expanded === "widgets" ? widgetPanel : providerPanel
    }
    Component {
        id: widgetPanel
        WidgetEditor {
            editor: card.editor
        }
    }
    Component {
        id: providerPanel
        ProviderEditor {
            editor: card.editor
        }
    }
}

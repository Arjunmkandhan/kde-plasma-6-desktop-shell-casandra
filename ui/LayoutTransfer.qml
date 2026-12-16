import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: transfer
    required property var studioEditor
    property string problem: ""
    ShellColors {
        id: ink
    }

    function addLayout() {
        try {
            if (document.text.length > 32768)
                throw new Error();
            const input = JSON.parse(document.text);
            const name = destination.text.trim();
            if (input.api !== 1 || Object.keys(input).length !== 2 || !input.layout || !Array.isArray(input.layout.items) || !name || studioEditor.prefs.layouts.some(p => p.name === name))
                throw new Error();
            // The core validates every field, reference, bound and count before previewing.
            input.layout.name = name;
            studioEditor.change(s => s.layouts.push(input.layout));
            problem = studioEditor.prefs.layouts.some(p => p.name === name) ? qsTr("Layout added. Select it to preview.") : qsTr("Check the widget IDs and grid bounds.");
        } catch (e) {
            problem = qsTr("Use a new name and a valid API 1 layout.");
        }
    }
    Description {
        text: qsTr("Export includes layout name, output names, timing and widget IDs. Install the matching widgets before importing. New layouts stay inactive.")
    }
    TextArea {
        id: document
        objectName: "layout-document"
        Layout.fillWidth: true
        Layout.minimumHeight: 72
        placeholderText: qsTr("Paste layout JSON or export the current layout")
        Accessible.name: placeholderText
        textFormat: TextEdit.PlainText
        wrapMode: TextEdit.WrapAnywhere
        color: ink.text
        selectByMouse: true
        onTextChanged: transfer.problem = ""
        background: Rectangle {
            color: ink.canvas
            radius: ink.radius
            border.color: document.activeFocus ? ink.accent : ink.line
        }
    }
    EntryField {
        id: destination
        objectName: "layout-name"
        maximumLength: 32
        placeholderText: qsTr("Name for imported layout")
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Chip {
            text: qsTr("Export")
            objectName: "export-layout"
            onClicked: {
                document.text = JSON.stringify({
                    api: 1,
                    layout: transfer.studioEditor.layout
                });
                document.forceActiveFocus();
                document.selectAll();
            }
        }
        Chip {
            text: qsTr("Import as new")
            objectName: "import-layout"
            enabled: !!destination.text.trim() && !!document.text.trim()
            onClicked: transfer.addLayout()
        }
    }
    Description {
        visible: !!text
        text: transfer.problem
    }
}

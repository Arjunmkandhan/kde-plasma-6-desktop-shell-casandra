import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: card
    required property var editor
    readonly property var prefs: editor.cfg.studio.search
    function change(fn) {
        const next = JSON.parse(JSON.stringify(editor.cfg.studio));
        fn(next.search);
        editor.edit("studio", next);
    }
    Description {
        text: qsTr("Choose providers, then Save. Use the prefixes in Launch. Searches are local until you explicitly open a link or run an action.")
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: [["math", qsTr("= Calculate")], ["files", qsTr("f Files")], ["bookmarks", qsTr("b Bookmarks")], ["web", qsTr("? Web")], ["clipboard", qsTr("clip Klipper")], ["emoji", qsTr(": Emoji")], ["developer", qsTr("! Developer")]]
            delegate: Chip {
                required property var modelData
                objectName: "provider-" + modelData[0]
                text: modelData[1]
                prominent: card.prefs.enabled.includes(modelData[0])
                Accessible.checkable: true
                Accessible.checked: prominent
                onClicked: card.change(s => {
                    if (prominent)
                        s.enabled = s.enabled.filter(v => v !== modelData[0]);
                    else
                        s.enabled.push(modelData[0]);
                })
            }
        }
    }
    Description {
        visible: card.prefs.enabled.includes("math")
        text: qsTr("Try = (12 + 3) / 5 or = 5 km to mi. Also supports kg/lb, c/f and GiB/MiB. Enter copies the result.")
    }
    Description {
        visible: card.prefs.enabled.includes("web")
        text: qsTr("? opens your query in DuckDuckGo. No remote suggestions.")
    }
    ColumnLayout {
        visible: card.prefs.enabled.includes("files")
        Layout.fillWidth: true
        Description {
            text: qsTr("Search filenames only in one chosen folder. Hidden files and symlinks are skipped. Enter reveals a result in Dolphin.")
        }
        Description {
            text: card.prefs.folder || qsTr("No folder selected")
        }
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Chip {
                text: qsTr("Choose folder")
                onClicked: {
                    const path = shell.studio.folder();
                    if (path)
                        card.change(s => s.folder = path);
                }
            }
            Chip {
                text: qsTr("Forget")
                enabled: !!card.prefs.folder
                onClicked: card.change(s => s.folder = "")
            }
        }
        RowLayout {
            EntryField {
                id: skip
                placeholderText: qsTr("Exclude a file or folder name")
                maximumLength: 80
            }
            Chip {
                text: qsTr("Exclude")
                enabled: !!skip.text.trim() && !card.prefs.exclude.includes(skip.text.trim())
                onClicked: card.change(s => s.exclude.push(skip.text.trim()))
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 4
            Repeater {
                model: card.prefs.exclude
                delegate: Chip {
                    required property string modelData
                    text: modelData + " ×"
                    hint: qsTr("Remove exclusion for %1").arg(modelData)
                    onClicked: card.change(s => s.exclude = s.exclude.filter(x => x !== modelData))
                }
            }
        }
    }
    Repeater {
        model: ["bookmarks", "developer"]
        delegate: ColumnLayout {
            id: group
            required property string modelData
            readonly property string key: modelData === "developer" ? "commands" : "bookmarks"
            visible: card.prefs.enabled.includes(modelData)
            Layout.fillWidth: true
            Title {
                text: group.key === "commands" ? qsTr("Developer actions") : qsTr("HTTPS bookmarks")
            }
            Description {
                text: group.key === "commands" ? qsTr("Use terminal, docker ps, podman ps or ssh followed by one trusted host alias. Runs in Konsole after confirmation.") : qsTr("Use public links without credentials. Names and links are stored in the profile.")
            }
            EntryField {
                id: label
                placeholderText: qsTr("Display name")
                maximumLength: 80
            }
            RowLayout {
                EntryField {
                    id: value
                    placeholderText: group.key === "commands" ? "ssh lab" : "https://example.org"
                    maximumLength: 512
                }
                Chip {
                    text: qsTr("Add")
                    enabled: !!label.text.trim() && !!value.text.trim()
                    onClicked: card.change(s => s[group.key].push({
                            name: label.text.trim(),
                            value: value.text.trim()
                        }))
                }
            }
            Repeater {
                model: card.prefs[group.key]
                delegate: RowLayout {
                    id: entry
                    required property var modelData
                    required property int index
                    Description {
                        text: entry.modelData.name + " · " + entry.modelData.value
                    }
                    Chip {
                        text: qsTr("Remove")
                        onClicked: card.change(s => s[group.key].splice(entry.index, 1))
                    }
                }
            }
        }
    }
    Description {
        text: qsTr("Recent launches last for this session. Plasma owns clipboard history. Clearing Klipper removes its entire history for all apps.")
    }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Chip {
            text: qsTr("Clear recent apps")
            onClicked: {
                shell.launcher.clearHistory();
                shell.dock.clearHistory();
            }
        }
        ConfirmChip {
            visible: card.prefs.enabled.includes("clipboard") && shell.studio.providers.includes("clipboard")
            label: qsTr("Clear Klipper")
            onConfirmed: shell.studio.clearClipboard()
        }
    }
}

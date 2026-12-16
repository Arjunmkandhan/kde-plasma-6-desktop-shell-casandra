import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: studio
    required property var editor
    readonly property var prefs: editor.cfg.studio
    readonly property var layout: prefs.layouts.find(p => p.name === prefs.selected)
    readonly property var available: ["@primary"].concat(shell.studio.outputs)
    readonly property var outputs: {
        let all = available.slice();
        for (const item of layout.items)
            if (!all.includes(item.output))
                all.push(item.output);
        return all;
    }
    readonly property var cells: layout.items.filter(item => item.output === output)
    property string output: "@primary"
    property string chosen: ""
    property var candidate: ({})
    property string problem: ""
    readonly property var selection: cells.find(p => p.id === chosen)
    ShellColors {
        id: ink
    }
    function change(fn) {
        let data = JSON.parse(JSON.stringify(prefs));
        fn(data, data.layouts.find(p => p.name === data.selected));
        editor.edit("studio", data);
    }
    function move(id, x, y, w, h) {
        chosen = id;
        change((s, p) => {
            const item = p.items.find(i => i.id === id && i.output === output);
            if (!item)
                return;
            item.x = Math.max(0, Math.min(x, 24 - w));
            item.y = Math.max(0, Math.min(y, 16 - h));
            item.w = Math.max(3, Math.min(w, 24 - item.x));
            item.h = Math.max(2, Math.min(h, 16 - item.y));
        });
    }
    function place(id) {
        chosen = id;
        change((s, p) => {
            const n = cells.length;
            p.items.push({
                id: id,
                output: output,
                x: (n % 3) * 8,
                y: (Math.floor(n / 3) % 4) * 4,
                w: 8,
                h: 4
            });
        });
    }
    function template(kind) {
        let id = "widget." + kind, n = 1;
        while (prefs.packages.some(p => p.manifest.id === id))
            id = "widget." + kind + "-" + (++n);
        const permission = ["clock", "calendar"].includes(kind) ? "time" : kind;
        const spec = {
            id: id,
            title: kind.charAt(0).toUpperCase() + kind.slice(1),
            kind: kind,
            version: 1,
            api: 1,
            permissions: kind === "label" ? [] : [permission]
        };
        if (kind === "label")
            spec.text = qsTr("Edit this caption");
        source.text = JSON.stringify(spec);
        review();
    }
    function review() {
        let result = shell.studio.inspect(source.text);
        problem = result.error || "";
        candidate = result.manifest || {};
    }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Chip {
            text: studio.prefs.visible ? qsTr("Desktop on") : qsTr("Desktop off")
            prominent: studio.prefs.visible
            onClicked: studio.change(s => s.visible = !s.visible)
        }
        Repeater {
            model: studio.prefs.layouts
            delegate: Chip {
                required property var modelData
                text: modelData.name
                selected: studio.prefs.selected === text
                onClicked: studio.change(s => s.selected = modelData.name)
            }
        }
    }
    Description {
        text: (shell.panel ? qsTr("Click-through desktop · changes apply on Save.") : qsTr("Preview only · panel mode draws saved widgets.")) + "  " + qsTr("Active: %1 (%2)").arg(shell.studio.profile).arg(shell.studio.reason)
    }
    RowLayout {
        EntryField {
            id: copyName
            placeholderText: qsTr("New profile name")
            maximumLength: 32
        }
        Chip {
            text: qsTr("Duplicate")
            enabled: !!copyName.text.trim()
            onClicked: studio.change((s, p) => {
                s.selected = copyName.text.trim();
                s.layouts.push({
                    name: s.selected,
                    items: p.items,
                    memory_seconds: p.memory_seconds
                });
            })
        }
        ConfirmChip {
            label: qsTr("Delete")
            visible: studio.prefs.layouts.findIndex(p => p.name === studio.prefs.selected) >= 6
            onConfirmed: studio.change((s, p) => {
                s.layouts = s.layouts.filter(l => l.name !== p.name);
                for (const k of ["ac", "battery"])
                    if (s[k] === p.name)
                        s[k] = "";
                s.selected = s.layouts[0].name;
            })
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: [5, 15, 60]
            delegate: Chip {
                required property int modelData
                text: qsTr("RAM · %1 s").arg(modelData)
                selected: studio.layout.memory_seconds === modelData
                onClicked: studio.change((s, p) => p.memory_seconds = modelData)
            }
        }
        Chip {
            text: qsTr("Transfer layout")
            objectName: "transfer-layout"
            selected: transfer.active
            onClicked: transfer.active = !transfer.active
        }
    }
    Loader {
        id: transfer
        Layout.fillWidth: true
        active: false
        sourceComponent: Component {
            LayoutTransfer {
                studioEditor: studio
            }
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: ["ac", "battery"]
            delegate: Chip {
                required property string modelData
                text: (modelData === "ac" ? qsTr("AC") : qsTr("Battery")) + " · " + (studio.prefs[modelData] || qsTr("Manual"))
                selected: !!studio.prefs[modelData]
                hint: qsTr("Assign the selected layout or clear its rule")
                onClicked: studio.change(s => s[modelData] = s[modelData] === s.selected ? "" : s.selected)
            }
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: studio.outputs
            delegate: Chip {
                required property string modelData
                text: modelData === "@primary" ? qsTr("Follow primary") : modelData + (studio.available.includes(modelData) ? "" : qsTr(" · offline"))
                prominent: studio.output === modelData
                onClicked: studio.output = modelData
            }
        }
    }
    Rectangle {
        id: grid
        objectName: "layout-grid"
        LayoutMirroring.enabled: false
        Layout.fillWidth: true
        implicitHeight: Math.max(168, width * 0.51)
        color: ink.canvas
        radius: ink.radius
        clip: true
        readonly property real dx: width / 24
        readonly property real dy: height / 16
        Repeater {
            model: 40
            delegate: Rectangle {
                required property int index
                x: index < 24 ? index * grid.dx : 0
                y: index < 24 ? 0 : (index - 24) * grid.dy
                width: index < 24 ? 1 : grid.width
                height: index < 24 ? grid.height : 1
                opacity: 0.42
                color: ink.line
            }
        }
        Text {
            visible: !studio.cells.length
            anchors.centerIn: parent
            text: qsTr("Place a widget to start")
            color: ink.muted
            font.pixelSize: ink.fontSize
        }
        Repeater {
            model: studio.cells
            delegate: BoardTile {
                id: tile
                required property var modelData
                readonly property var pkg: studio.prefs.packages.find(p => p.manifest.id === modelData.id)
                manifest: pkg?.manifest || ({
                        title: "",
                        kind: ""
                    })
                compact: true
                highlighted: studio.chosen === modelData.id
                opacity: pkg?.enabled ? 1 : 0.45
                z: highlighted ? 1 : 0
                property var draft: null
                readonly property var box: draft || modelData
                x: box.x * grid.dx + 2
                y: box.y * grid.dy + 2
                width: box.w * grid.dx - 4
                height: box.h * grid.dy - 4
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    property point start
                    property bool resizing
                    onPressed: mouse => {
                        studio.chosen = tile.modelData.id;
                        start = mapToItem(grid, mouse.x, mouse.y);
                        resizing = mouse.x > width - 22 && mouse.y > height - 22;
                    }
                    onPositionChanged: mouse => {
                        if (!pressed)
                            return;
                        const pos = mapToItem(grid, mouse.x, mouse.y);
                        const dx = Math.round((pos.x - start.x) / grid.dx), dy = Math.round((pos.y - start.y) / grid.dy);
                        const m = tile.modelData;
                        tile.draft = resizing ? {
                            x: m.x,
                            y: m.y,
                            w: Math.max(3, Math.min(24 - m.x, m.w + dx)),
                            h: Math.max(2, Math.min(16 - m.y, m.h + dy))
                        } : {
                            x: Math.min(24 - m.w, Math.max(0, m.x + dx)),
                            y: Math.min(16 - m.h, Math.max(0, m.y + dy)),
                            w: m.w,
                            h: m.h
                        };
                    }
                    onCanceled: tile.draft = null
                    onReleased: {
                        const m = tile.draft;
                        tile.draft = null;
                        if (m)
                            studio.move(tile.modelData.id, m.x, m.y, m.w, m.h);
                    }
                }
                Text {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    text: "◢ "
                    color: ink.accent
                }
            }
        }
    }
    Description {
        text: qsTr("Drag to move or pull the lower corner to resize. Select a placed widget below for keyboard controls.")
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        visible: !!studio.selection
        Repeater {
            model: [[qsTr("Left"), -1, 0, 0, 0], [qsTr("Right"), 1, 0, 0, 0], [qsTr("Up"), 0, -1, 0, 0], [qsTr("Down"), 0, 1, 0, 0], [qsTr("Wider"), 0, 0, 1, 0], [qsTr("Narrower"), 0, 0, -1, 0], [qsTr("Taller"), 0, 0, 0, 1], [qsTr("Shorter"), 0, 0, 0, -1]]
            delegate: Chip {
                required property var modelData
                objectName: "adjust-" + index
                required property int index
                text: modelData[0]
                onClicked: {
                    let m = studio.selection, d = modelData;
                    studio.move(m.id, m.x + d[1], m.y + d[2], Math.min(24 - m.x, m.w + d[3]), Math.min(16 - m.y, m.h + d[4]));
                }
            }
        }
        Chip {
            text: qsTr("Unplace")
            onClicked: studio.change((s, p) => p.items = p.items.filter(i => i.output !== studio.output || i.id !== studio.chosen))
        }
    }
    Title {
        text: qsTr("Installed widgets")
    }
    Repeater {
        model: studio.prefs.packages
        delegate: ColumnLayout {
            id: installed
            required property var modelData
            required property int index
            readonly property var spec: modelData.manifest
            readonly property bool placed: studio.cells.some(i => i.id === spec.id)
            Description {
                text: installed.spec.title + "  ·  " + installed.spec.id + "  v" + installed.spec.version + "  ·  " + (installed.spec.permissions.join(", ") || qsTr("No access"))
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                Chip {
                    objectName: "place-" + installed.spec.id
                    text: installed.placed ? qsTr("Select") : qsTr("Place")
                    hint: text + " " + installed.spec.title
                    selected: installed.placed && studio.chosen === installed.spec.id
                    onClicked: if (installed.placed)
                        studio.chosen = installed.spec.id
                    else
                        studio.place(installed.spec.id)
                }
                Chip {
                    hint: text + " " + installed.spec.title
                    text: installed.modelData.enabled ? qsTr("Disable") : qsTr("Enable")
                    onClicked: studio.change(s => s.packages[installed.index].enabled = !installed.modelData.enabled)
                }
                Chip {
                    hint: text + " " + installed.spec.title
                    text: qsTr("Edit")
                    onClicked: {
                        source.text = JSON.stringify(installed.spec);
                        studio.review();
                    }
                }
                ConfirmChip {
                    hint: text + " " + installed.spec.title
                    label: qsTr("Remove")
                    onConfirmed: studio.change(s => {
                        for (let p of s.layouts)
                            p.items = p.items.filter(i => i.id !== installed.spec.id);
                        s.packages.splice(installed.index, 1);
                    })
                }
            }
        }
    }
    Title {
        text: qsTr("Add a widget")
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: ["clock", "calendar", "label", "media", "weather", "memory"]
            delegate: Chip {
                required property string modelData
                objectName: "template-" + modelData
                text: modelData
                onClicked: studio.template(modelData)
            }
        }
    }
    TextArea {
        id: source
        objectName: "manifest-json"
        Layout.fillWidth: true
        Layout.minimumHeight: 75
        wrapMode: TextEdit.WrapAnywhere
        color: ink.text
        textFormat: TextEdit.PlainText
        placeholderText: qsTr("Select a template or paste a JSON manifest")
        Accessible.name: placeholderText
        background: Rectangle {
            color: ink.canvas
            radius: ink.radius
            border.color: source.activeFocus ? ink.accent : ink.line
        }
        onTextChanged: {
            studio.candidate = {};
            studio.problem = "";
        }
    }
    Description {
        visible: !!text
        text: studio.problem || (studio.candidate.id ? qsTr("%1 · API 1 · v%2 · access: %3").arg(studio.candidate.id).arg(studio.candidate.version).arg(studio.candidate.permissions.join(", ") || qsTr("none")) : "")
    }
    Description {
        readonly property var installed: studio.prefs.packages.find(p => p.manifest.id === studio.candidate.id)
        visible: !!installed
        text: installed ? qsTr("Installed v%1 · review before replacing in all profiles").arg(installed.manifest.version) : ""
    }
    Description {
        text: qsTr("Weather uses the saved location while placed. Media reads local player details. RAM refresh follows the selected profile. Captions are plain text stored in your profile.")
    }
    Flow {
        Layout.fillWidth: true
        spacing: 5
        Chip {
            text: qsTr("Review")
            onClicked: studio.review()
        }
        Chip {
            objectName: "install-widget"
            readonly property int found: studio.prefs.packages.findIndex(p => p.manifest.id === studio.candidate.id)
            text: found < 0 ? qsTr("Allow and install") : qsTr("Allow replacement")
            enabled: !!studio.candidate.id
            prominent: true
            onClicked: {
                const index = found, spec = studio.candidate;
                studio.change(s => {
                    if (index < 0)
                        s.packages.push({
                            enabled: true,
                            manifest: spec
                        });
                    else
                        s.packages[index].manifest = spec;
                });
            }
        }
    }
}

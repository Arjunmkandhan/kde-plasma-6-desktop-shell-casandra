import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Card {
    id: card
    required property var editor
    readonly property var design: editor.cfg.design
    property string scope: "all"
    visible: editor.matches("appearance colors palette style preset cream ink sage oled contrast typography font text size accent icon monochrome radius border spacing density opacity theme import export")
    function adjust(patch) {
        editor.edit("design", Object.assign({}, design, patch))
    }
    function setAccent(value) {
        const next = Object.assign({}, design.accents)
        if (value) next[scope] = value
        else delete next[scope]
        adjust({accents: next})
    }

    RowLayout {
        Title { text: "Appearance" }
        Item { Layout.fillWidth: true }
        Row {
            spacing: 4
            Repeater {
                model: [card.colors.canvas, card.colors.tint, card.colors.accent, card.colors.text]
                delegate: Rectangle {
                    required property color modelData
                    width: 18; height: 18; radius: 9
                    color: modelData
                    border.color: card.colors.line
                }
            }
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: ["cream","ink","sage","oled","contrast"]
            delegate: Chip {
                required property string modelData
                objectName: "theme-" + modelData
                text: modelData === "oled" ? "OLED" : modelData[0].toUpperCase()+modelData.slice(1)
                prominent: !editor.cfg.follow_wallpaper && editor.cfg.theme === modelData
                onClicked: shell.preview(Object.assign({},editor.cfg,{theme:modelData,follow_wallpaper:false}))
            }
        }
    }
    Description {
        text: editor.cfg.follow_wallpaper ? shell.paletteFeed.status : "Fixed colors  ·  Choose Follow SKWD in Wallpaper for automatic updates."
    }
    RowLayout {
        Title { text: "Shape and type"; font.pixelSize: card.colors.fontSize }
        Item { Layout.fillWidth: true }
        Chip {
            text: detailed.visible ? "Less" : "Customize"
            objectName: "customize"
            selected: detailed.visible
            onClicked: card.expanded = !card.expanded
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        Chip { text: "Rounded"; onClicked: card.adjust({radius:22,spacing:10,outline:true,opacity:100}) }
        Chip { text: "Compact"; onClicked: card.adjust({radius:8,spacing:5,outline:false,opacity:100}) }
        Chip { text: "Glass"; onClicked: card.adjust({radius:18,spacing:12,outline:true,opacity:92}) }
    }
    property bool expanded: false
    Connections {
        target: editor
        function onFilterChanged() {
            if (editor.filter.length && card.visible && !editor.matches("appearance colors palette theme"))
                card.expanded = true
        }
    }
    ColumnLayout {
        id: detailed
        visible: card.expanded
        Layout.fillWidth: true
        spacing: card.colors.gap
        Repeater {
            model: [["Text","text_size",13,18],["Icon","icon_size",16,28],["Corners","radius",0,28],
                    ["Spacing","spacing",4,16],["Panel opacity","opacity",90,100]]
            delegate: RowLayout {
                required property var modelData
                Description { text: modelData[0] + "   " + card.design[modelData[1]] + (modelData[1] === "opacity" ? "%" : " px") }
                Slider {
                    Accessible.name: modelData[0]
                    Layout.preferredWidth: 140
                    from: modelData[2]; to: modelData[3]; stepSize: 1
                    value: card.design[modelData[1]]
                    onMoved: card.adjust({[modelData[1]]:Math.round(value)})
                }
            }
        }
        Flow {
            Layout.fillWidth: true; spacing: 4
            Chip { text: "Outline"; selected: card.design.outline; onClicked: card.adjust({outline:!selected}) }
            Chip { text: "Tint icons"; selected: card.design.monochrome; onClicked: card.adjust({monochrome:!selected}) }
        }
        Title { text: "Accent" }
        Flow {
            Layout.fillWidth: true; spacing: 4
            Repeater {
                model: ["all"].concat(Object.keys(editor.names))
                delegate: Chip {
                    required property string modelData
                    text: editor.names[modelData] || "Default"
                    scope: modelData
                    selected: card.scope === modelData
                    onClicked: card.scope = modelData
                }
            }
        }
        RowLayout {
            EntryField {
                id: code
                placeholderText: "#RRGGBB"
                maximumLength: 7
                text: card.design.accents[card.scope] || ""
            }
            Chip { text: "Apply"; enabled: /^#[0-9a-fA-F]{6}$/.test(code.text); onClicked: card.setAccent(code.text) }
            Chip { text: "Clear"; onClicked: { card.setAccent(""); code.clear() } }
        }
        Description {
            text: shell.tokens.skipped ? "Low contrast · " + shell.tokens.skipped + " accent overrides inactive on these colors."
                                       : "Accents need 4.5∶1 contrast on all text surfaces."
        }
        EntryField { id: transfer; placeholderText: "Paste or copy a fixed style preset"; maximumLength: 4097 }
        RowLayout {
            Chip {
                text: "Export style"
                onClicked: {
                    transfer.text = JSON.stringify({version:1,theme:editor.cfg.theme,design:card.design})
                    transfer.forceActiveFocus()
                    transfer.selectAll()
                }
            }
            Chip { text: "Import style"; onClicked: shell.importStyle(transfer.text) }
        }
    }
}

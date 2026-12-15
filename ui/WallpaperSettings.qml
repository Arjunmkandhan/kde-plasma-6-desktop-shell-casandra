import QtQuick
import QtQuick.Layouts

Card {
    id: card
    required property var editor
    visible: editor.matches("wallpaper skwd-wall custom picker lock screen mixer library profile playlist")
    readonly property string mode: editor.cfg.picker
    readonly property bool active: mode !== "off" && !shell.state.readOnly
    property var info: ({})
    property string error: ""
    function refresh() {
        error = ""
        info = shell.picker.inspect()
    }
    function report(reply) {
        error = reply.startsWith("error") ? reply : ""
        if (error) info = shell.picker.inspect()
    }
    function selectMode(value) {
        const next = Object.assign({}, editor.cfg, {picker: value})
        if (value === "off") {
            next.shortcuts = Object.assign({}, next.shortcuts)
            for (const key in next.shortcuts)
                if (key.startsWith("wallpaper.")) delete next.shortcuts[key]
        }
        shell.preview(next)
    }
    onModeChanged: refresh()
    Component.onCompleted: refresh()

    Title { text: "Wallpaper colors" }
    RowLayout {
        Chip {
            objectName: "follow-wallpaper"
            text: selected ? "Following SKWD" : "Follow SKWD"
            selected: editor.cfg.follow_wallpaper
            enabled: !shell.state.readOnly
            onClicked: editor.edit("follow_wallpaper", !selected)
        }
        Chip {
            text: "Refresh colors"
            enabled: editor.cfg.follow_wallpaper && !shell.state.readOnly
            onClicked: shell.paletteFeed.refresh()
        }
    }
    Description { text: shell.paletteFeed.status }
    Title { text: "Wallpaper  ·  SKWD-Wall Custom" }
    Description { text: "Auto prefers your local installation. Off also clears Casandra’s wallpaper shortcuts on save." }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        enabled: !shell.state.readOnly
        Repeater {
            model: ["auto", "local", "system", "off"]
            delegate: Chip {
                required property string modelData
                objectName: "picker-" + modelData
                text: modelData[0].toUpperCase() + modelData.slice(1)
                selected: card.mode === modelData
                onClicked: card.selectMode(modelData)
            }
        }
    }
    Description { text: card.info.error || card.info.location || "" }
    Flow {
        Layout.fillWidth: true
        visible: card.active
        enabled: !shell.picker.busy
        spacing: 4
        Chip {
            objectName: "picker-open"
            prominent: true
            text: "Open picker"
            enabled: !!card.info.location
            onClicked: card.report(shell.action("wallpaper.open"))
        }
        Chip {
            text: "Mixer"
            enabled: !!card.info.location
            onClicked: card.report(shell.action("wallpaper.mixer"))
        }
        Chip { text: "Refresh"; onClicked: card.refresh() }
    }
    RowLayout {
        visible: card.active && !!card.info.location
        EntryField {
            id: profile
            placeholderText: "SKWD library profile ID"
            maximumLength: 128
        }
        Chip {
            text: "Open profile"
            enabled: !shell.picker.busy && profile.text.trim().length > 0
            onClicked: card.report(shell.picker.profile(profile.text))
        }
    }
    Description {
        visible: card.active && !!card.info.location
        text: card.info.controls ? "With beta.29, toggle settings in the running picker or step the active playlist on all outputs." : "Use Settings in the picker for sources and lock preferences. Playlist controls require skwd-helm."
    }
    Flow {
        Layout.fillWidth: true
        spacing: 4
        visible: card.active && !!card.info.controls
        enabled: !shell.picker.busy
        Chip { text: "Toggle settings"; onClicked: card.report(shell.action("wallpaper.settings")) }
        Chip { text: "Previous"; onClicked: card.report(shell.action("wallpaper.previous")) }
        Chip { text: "Next"; onClicked: card.report(shell.action("wallpaper.next")) }
    }
    Description { visible: text.length > 0; text: card.error || shell.picker.status }
    Description {
        visible: card.active
        text: "In the picker\nEnter   ·   Apply desktop\nSuper + Shift + Enter   ·   Lock screen only\nSuper + Ctrl + Enter   ·   Lock first, then desktop on success\nEsc   ·   Close"
    }
    Description {
        visible: card.active
        text: "Both lock shortcuts select Static image. Videos and scenes need a cached still. Enter follows your existing lock preference."
    }
}

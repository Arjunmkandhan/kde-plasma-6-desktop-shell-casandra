import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

ColumnLayout {
    id: panel
    required property var editor
    readonly property var layout: editor.cfg.dashboard.tabs.length===3 ?
        Object.assign({},editor.cfg.dashboard,{tabs:editor.cfg.dashboard.tabs.concat(["controls","metrics","notifications","launcher"])}) :
        editor.cfg.dashboard
    readonly property var names: ({home:"Today",media:"Media",workspaces:"Workspaces",calendar:"Calendar",session:"Session",weather:"Weather",controls:"Controls",metrics:"Performance",notifications:"Inbox",launcher:"Launch"})
    Layout.fillWidth: true
    readonly property bool showLayout: editor.matches("dashboard calendar session cards tabs drawer placement size collapse")
    readonly property bool showWeather: editor.matches("weather forecast location coordinates dashboard")
    readonly property bool showMedia: editor.matches("media music preferred player mpris dashboard")
    visible: showLayout || showWeather || showMedia
    function change(field,value) {
        editor.edit("dashboard", Object.assign({},layout,{[field]:value}))
    }
    function reorder(field,i,delta) {
        const items=layout[field].slice()
        items.splice(i+delta,0,items.splice(i,1)[0])
        change(field,items)
    }
    Card {
        visible: panel.showLayout
        RowLayout {
            Title { text: "Dashboard" }
            Item { Layout.fillWidth: true }
            Chip { text: selected ? "Enabled" : "Off"; selected: panel.layout.enabled; onClicked: panel.change("enabled",!selected) }
            Chip { text: "Try"; enabled: panel.layout.enabled; onClicked: shell.action("dashboard.toggle") }
        }
        Description { text: "Open from the clock or date. Use Ctrl+Tab to switch tabs and Esc to close. Auto follows the bar edge." }
        Flow {
            Layout.fillWidth: true; spacing: 4
            Repeater {
                model: ["auto","top","bottom","left","right"]
                delegate: Chip {
                    required property string modelData
                    text: modelData[0].toUpperCase()+modelData.slice(1)
                    selected: panel.layout.placement===modelData
                    onClicked: panel.change("placement",modelData)
                }
            }
        }
        Repeater {
            model: ["width","height"]
            delegate: RowLayout {
                required property string modelData
                Description { text: modelData+"   "+panel.layout[modelData]+" px" }
                Slider {
                    Layout.preferredWidth: 140
                    Accessible.name: "Dashboard "+modelData
                    from: 360; to: modelData==="width"?800:900; stepSize: 10
                    value: panel.layout[modelData]
                    onMoved: panel.change(modelData,Math.round(value))
                }
            }
        }
        Repeater {
            model: ["tabs","cards"]
            delegate: ColumnLayout {
                id: list
                required property string modelData
                Layout.fillWidth: true
                Title { text: modelData==="tabs"?"Tabs":"Today cards" }
                Repeater {
                    model: panel.layout[list.modelData]
                    delegate: RowLayout {
                        id: row
                        required property string modelData
                        required property int index
                        Description { text: panel.names[row.modelData] }
                        Chip {
                            visible: list.modelData==="cards"
                            text: selected ? "Shown" : "Hidden"
                            selected: !panel.layout.collapsed.includes(row.modelData)
                            onClicked: panel.change("collapsed",selected ? panel.layout.collapsed.concat([row.modelData]) :
                                                     panel.layout.collapsed.filter(c=>c!==row.modelData))
                        }
                        Chip { text: "↑"; hint: "Move earlier"; enabled: row.index>0; onClicked: panel.reorder(list.modelData,row.index,-1) }
                        Chip { text: "↓"; hint: "Move later"; enabled: row.index+1<panel.layout[list.modelData].length; onClicked: panel.reorder(list.modelData,row.index,1) }
                    }
                }
            }
        }
    }
    Card {
        visible: panel.showWeather
        enabled: !shell.state.readOnly
        Title { text: "Weather  ·  Open-Meteo" }
        Description {
            text: "Optional. Save to send the coordinates below to Open-Meteo when Today is visible. No device location access. The label stays on this computer. Cached in memory for 15 minutes."
        }
        EntryField { id: label; text: editor.cfg.weather.label; placeholderText: "Location label (optional)"; maximumLength: 80 }
        RowLayout {
            EntryField { id: lat; text: editor.cfg.weather.latitude; placeholderText: "Latitude"; maximumLength: 20 }
            EntryField { id: lon; text: editor.cfg.weather.longitude; placeholderText: "Longitude"; maximumLength: 20 }
        }
        Flow {
            Layout.fillWidth: true; spacing: 4
            Chip {
                text: "Use location"
                enabled: !!lat.text.trim() && !!lon.text.trim()
                onClicked: editor.edit("weather",{enabled:true,label:label.text.trim(),latitude:lat.text.trim(),longitude:lon.text.trim()})
            }
            Chip {
                text: "Disable and clear"
                onClicked: {
                    editor.edit("weather",{enabled:false,label:"",latitude:"",longitude:""})
                    label.clear(); lat.clear(); lon.clear()
                }
            }
        }
        Description {
            text: editor.cfg.weather.enabled ? "Location selected. Save to confirm. Weather also needs the Today card set to Shown." : "Off. No location requested."
        }
    }
    Card {
        visible: panel.showMedia
        enabled: !shell.state.readOnly
        Title { text: "Media" }
        Description { text: "Use an MPRIS player without signing in. Auto prefers a playing source. Enter a player ID from its tooltip to prefer it when available." }
        Chip {
            selected: editor.cfg.media.enabled
            text: selected ? "Media enabled" : "Media off"
            onClicked: editor.edit("media", Object.assign({},editor.cfg.media,{enabled:!selected}))
        }
        EntryField { id: preferred; text: editor.cfg.media.preferred; placeholderText: "org.mpris.MediaPlayer2.…"; maximumLength: 255 }
        RowLayout {
            Chip { text: "Prefer"; onClicked: editor.edit("media", Object.assign({},editor.cfg.media,{preferred:preferred.text.trim()})) }
            Chip { text: "Auto"; onClicked: {editor.edit("media",Object.assign({},editor.cfg.media,{preferred:""}));preferred.clear()} }
        }
    }
}

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic

Card {
    id: month
    objectName: "month-card"
    readonly property date today: shell.dashboard.now
    property date selection: today
    readonly property int weekday: Qt.locale().firstDayOfWeek % 7
    readonly property int start: (new Date(selection.getFullYear(),selection.getMonth(),1).getDay()-weekday+7)%7
    readonly property int days: new Date(selection.getFullYear(),selection.getMonth()+1,0).getDate()
    function offset(n) {
        const d=new Date(selection.getFullYear(),selection.getMonth()+n,1,12)
        d.setDate(Math.min(selection.getDate(),new Date(d.getFullYear(),d.getMonth()+1,0).getDate()))
        selection=d
    }
    function move(n) {
        const d=new Date(selection)
        d.setDate(d.getDate()+n)
        selection=d
    }
    RowLayout {
        Title { text: Qt.formatDate(month.selection,"MMMM yyyy"); Layout.fillWidth: true; elide: Text.ElideRight }
        Chip { text: "‹"; hint: "Previous month"; onClicked: month.offset(-1) }
        Chip { text: "Today"; objectName: "today"; onClicked: month.selection=Qt.binding(()=>month.today) }
        Chip { text: "›"; hint: "Next month"; objectName: "next-month"; onClicked: month.offset(1) }
    }
    Grid {
        id: grid
        activeFocusOnTab: true
        Accessible.role: Accessible.Table
        Accessible.name: Qt.formatDate(month.selection,"dddd, d MMMM yyyy")
        Keys.onLeftPressed: month.move(-1)
        Keys.onRightPressed: month.move(1)
        Keys.onUpPressed: month.move(-7)
        Keys.onDownPressed: month.move(7)
        Keys.onPressed: event => {
            if (event.key===Qt.Key_PageUp || event.key===Qt.Key_PageDown) {
                month.offset(event.key===Qt.Key_PageUp ? -1 : 1)
                event.accepted=true
            }
        }
        Layout.fillWidth: true
        columns: 7
        Repeater {
            model: 7
            delegate: Text {
                required property int index
                width: Math.floor(parent.width/7); height: 25
                text: Qt.locale().dayName((month.weekday+index)%7,Locale.ShortFormat)
                horizontalAlignment: Text.AlignHCenter
                color: month.colors.muted
                font.pixelSize: 12
            }
        }
        Repeater {
            model: 42
            delegate: AbstractButton {
                id: cell
                required property int index
                readonly property int day: index-month.start+1
                readonly property bool chosen: day===month.selection.getDate()
                readonly property bool today: day===month.today.getDate() && month.today.getMonth()===month.selection.getMonth() &&
                                              month.today.getFullYear()===month.selection.getFullYear()
                width: Math.floor(parent.width/7); height: 32
                enabled: day>0 && day<=month.days
                opacity: enabled ? 1 : 0
                focusPolicy: Qt.NoFocus
                Accessible.name: enabled ? day+" "+Qt.formatDate(month.selection,"MMMM yyyy") : ""
                Accessible.selected: chosen
                onClicked: { grid.forceActiveFocus(); month.move(day-month.selection.getDate()) }
                background: Rectangle {
                    radius: Math.min(16,month.colors.radius)
                    color: cell.chosen ? month.colors.accent : cell.today || cell.hovered ? month.colors.tint : "transparent"
                    border.width: grid.activeFocus && cell.chosen ? 2 : 0
                    border.color: month.colors.text
                }
                contentItem: Text {
                    text: cell.enabled ? cell.day : ""
                    color: cell.chosen ? month.colors.surface : month.colors.text
                    font.pixelSize: month.colors.fontSize
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
    Description { text: Qt.formatDate(month.selection,"dddd, d MMMM yyyy") }
}

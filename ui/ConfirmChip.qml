import QtQuick
Chip {
    id: button
    required property string label
    signal confirmed()
    text: selected ? "Confirm " + label : label
    prominent: selected
    onClicked: {
        if (selected) { selected=false; confirmed() }
        else { selected=true; reset.restart() }
    }
    Timer { id: reset; interval: 4000; onTriggered: button.selected=false }
}

import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: area
    Layout.fillWidth: true
    readonly property var prefs: shell.state.config.services
    readonly property var art: shell.art.data
    ShellColors {id: tones}
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 144
        visible: !area.prefs.disabled.includes("art") && (!!area.art.source || area.prefs.mascot)
        radius: tones.radius
        color: area.art.accent || tones.tint
        Image {
            anchors.fill: parent
            anchors.margins: 6
            source: area.art.source || ""
            fillMode: Image.PreserveAspectFit
            cache: false
            asynchronous: true
        }
        Rectangle {
            visible: !area.art.source
            anchors.centerIn: parent
            width: 104; height: 68; radius: 22
            color: tones.accent
            Rectangle { width: 4; height: 23; radius: 2; x: 77; y: -18; color: tones.accent; rotation: 25 }
            Repeater {
                model: 2
                Rectangle { required property int index; x: 30+index*35; y: 19; width: 9; height: 14; radius: 5; color: tones.surface }
            }
            Rectangle { x: 38; y: 44; width: 28; height: 5; radius: 3; color: tones.surface }
        }
    }
    Canvas {
        id: spectrum
        Layout.fillWidth: true
        implicitHeight: area.prefs.spectrum==="circle"?158:78
        visible: shell.sound.levels.length>0
        Connections {target: shell.sound; function onFrame(){if(spectrum.visible)spectrum.requestPaint()} }
        onPaint: {
            const ctx=getContext("2d"), levels=shell.sound.levels, n=levels.length
            ctx.clearRect(0,0,width,height)
            ctx.strokeStyle=tones.accent
            ctx.lineCap="round"
            ctx.lineWidth=3
            ctx.beginPath()
            for(let i=0;i<n;++i){
                const v=levels[i],x=(i+.5)*width/n
                if(area.prefs.spectrum==="circle"){
                    const angle=i*Math.PI*2/n,c=Math.cos(angle),s=Math.sin(angle)
                    ctx.moveTo(width/2+c*38,height/2+s*38)
                    ctx.lineTo(width/2+c*(40+v*34),height/2+s*(40+v*34))
                }else if(area.prefs.spectrum==="wave"){
                    if(!i)ctx.moveTo(x,height/2)
                    ctx.lineTo(x,height/2-v*(height/2-4))
                }else{
                    ctx.moveTo(x,height-4)
                    ctx.lineTo(x,height-6-v*(height-10))
                }
            }
            ctx.stroke()
        }
    }
    Description {
        visible: area.prefs.spectrum!=="off"
        text: shell.sound.status || "Output capture inactive · check playback, saved consent and lock state."
    }
    Chip { id: lyrics; visible: !!area.art.lyrics; text: selected?"Hide lyrics":"Show lyrics"; onClicked: selected=!selected }
    Description { visible: lyrics.visible && lyrics.selected; text: visible?area.art.lyrics:"" }
}

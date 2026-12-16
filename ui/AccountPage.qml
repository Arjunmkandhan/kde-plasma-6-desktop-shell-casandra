import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
ColumnLayout {
    id: root
    readonly property string idp: deskHub.page
    readonly property var session: deskHub.account
    readonly property bool external: ["telegram","whatsapp","discord"].includes(idp)
    readonly property bool google: ["calendar","mail"].includes(idp)
    readonly property bool publicProfile: idp==="codeforces"
    readonly property var description: ({
        github:"Use a device-enabled OAuth App for public repositories. For selected private repositories use a GitHub App installed only on those repositories with read permissions. Casandra only reads data.",
        spotify:"Requires an eligible Spotify app. Read profile, saved tracks and playback state. Register http://127.0.0.1:8000/callback for PKCE. Player controls remain available in Media without sign-in.",
        calendar:"Read your Google identity and primary calendar events for the next 30 days (calendar.events.readonly). Use a separate Desktop client and Cloud project from Gmail.",
        mail:"Read Google identity and the inbox unread count. gmail.metadata permits message metadata. Casandra requests only the label count. Use a separate project from Calendar.",
        whatsapp:"Use Linked devices on your phone to pair with WhatsApp Web. Return here after pairing. To sign out, open Linked devices and unlink the browser.",
        telegram:"Open Telegram Desktop or Telegram Web and complete login there. Review or end sessions under Settings → Devices in Telegram.",
        discord:"Sign in through Discord. Log out in Discord settings. Casandra has no access to your personal chats or credentials.",
        codeforces:"Look up the public profile and rating for a handle. The handle goes to Codeforces only on request."
    })
    readonly property var widgets: ({
        github:[["graph","Contributions"],["repos","Repositories"],["pulls","Pull requests"],["issues","Issues"],["reviews","Review requests"],["notifications","Notifications"]],
        spotify:[["library","Saved tracks"],["playback","Playback state"]],
        calendar:[["agenda","Agenda"]],mail:[["mail","Inbox count"]]
    })
    property string mode:"public"
    property bool customize:false
    readonly property var hidden:deskHub.data.disabled||[]
    readonly property bool expired:!!session.expires && session.expires<=clock && session.verified
    function widgetId(id){return id==="mail"?"inbox":id}
    property double clock:Date.now()/1000
    function stamp(seconds){return new Date(seconds*1000).toLocaleString()}
    Timer { interval:1000; repeat:true; running:!!root.session.deadline || !!root.session.updated || !!root.session.expires; onTriggered:root.clock=Date.now()/1000 }
    Card {
        Description { text:root.description[root.idp] || "" }
        Description { visible:root.external; text:"External session / unverified. Casandra cannot verify pairing or logout. Closing this page leaves the client session intact." }
        Chip { visible:root.external; text:root.idp==="telegram"?"Open Telegram":"Open official web client"; onClicked:deskHub.open("provider") }
        Flow {
            visible:root.idp==="github"
            Layout.fillWidth:true
            spacing:4
            Repeater {
                model:[["public","Public only"],["private","Selected private"],["notifications","Public + notifications"]]
                delegate:Chip {
                    required property var modelData
                    text:modelData[1]
                    prominent:root.mode===modelData[0]
                    enabled:!root.session.busy
                    onClicked:root.mode=modelData[0]
                }
            }
        }
        Description {
            visible: root.idp==="github" && root.mode==="notifications"
            text:"The notifications scope also permits marking notifications read. Casandra makes read requests only. This grant can reveal private notification titles."
        }
        Description {
            visible:!root.external&&!root.publicProfile
            text:"Credentials stay in KWallet until disconnected. Connect replaces this provider’s stored grant after identity verification. Test / sync reads an existing grant. Results stay in memory until cleared or you leave this page."
        }
        EntryField {
            id: credential
            visible: !root.external
            placeholderText:root.publicProfile?"Public handle":root.google?"Path to private Desktop client JSON":"Registered public client ID"
            enabled:!root.session.busy
            onAccepted:if(root.publicProfile)deskHub.fetch("codeforces",text)
        }
        Flow {
            visible: !root.external
            Layout.fillWidth:true
            spacing:5
            Chip { text:"Choose JSON"; visible:root.google; enabled:!root.session.busy; onClicked:credential.text=deskHub.choose("client") }
            Chip {
                prominent:true
                text:root.publicProfile?"Look up":"Connect"
                enabled:!!credential.text.trim()&&!root.session.busy
                onClicked:root.publicProfile?deskHub.fetch("codeforces",credential.text):deskHub.connectAccount("connect",credential.text,root.mode)
            }
            Chip { text:"Test / sync"; visible:!root.publicProfile; enabled:!root.session.busy; onClicked:deskHub.connectAccount("sync") }
            Chip { text:"Cancel"; visible:!!root.session.busy&&!root.session.saving; onClicked:deskHub.connectAccount("cancel") }
        }
        Title { visible:!!text; text:root.session.code?"Device code   "+root.session.code:""; font.pixelSize:21 }
        Description {
            visible: !root.external
            text:root.expired?"Session expired · use Test / sync":(root.publicProfile&&root.session.status==="Not connected"?"Public lookup":root.session.status || "")+
                (root.session.deadline?" · "+Math.max(0,Math.ceil(root.session.deadline-root.clock))+" s":"")+
                (root.session.identity?"\nLast verified · "+root.session.identity+(root.idp==="github"?" · "+root.session.mode:""):"")+
                (root.session.synced?"\nLast sync · "+root.stamp(root.session.synced):"")+
                (root.session.expires?"\nAccess expires · "+root.stamp(root.session.expires):"")
        }
        Flow {
            visible:!root.external&&!root.session.busy
            Layout.fillWidth:true
            spacing:4
            Chip { text:"Clear cache"; onClicked:deskHub.connectAccount("clear") }
            ConfirmChip { visible:!root.publicProfile; label:"Disconnect"; onConfirmed:deskHub.connectAccount("remove") }
            Chip { visible:!root.publicProfile; text:"Review / revoke online"; onClicked:deskHub.open("provider") }
        }
    }
    Flow {
        visible:root.session.verified && !root.expired
        Chip { text:root.customize?"Done":"Choose widgets"; onClicked:root.customize=!root.customize }
        Chip { text:"Local player controls";visible:root.idp==="spotify" && shell.state.config.media.enabled;onClicked:shell.action("media.toggle") }
        Layout.fillWidth:true
        spacing:5
        Repeater {
            model:(root.widgets[root.idp] || []).concat(root.customize && root.idp==="github"?[["runs","Actions"],["releases","Releases"]]:[])
            delegate:Chip {
                required property var modelData
                visible:(modelData[0]!=="notifications"||root.session.mode==="notifications") && (root.customize||!root.hidden.includes(root.widgetId(modelData[0])))
                enabled:!root.session.busy&&!deskHub.busy
                prominent:root.customize?!root.hidden.includes(root.widgetId(modelData[0])):root.session.widget===modelData[0]
                text:modelData[1]
                onClicked:root.customize?deskHub.edit("toggle",root.widgetId(modelData[0])):deskHub.fetch(modelData[0])
            }
        }
    }
    Card {
        visible:root.idp==="github"
        Title { text:"Pinned repositories" }
        Description { text:"Save up to ten names locally. Choose a widget to fetch data for one repository." }
        RowLayout {
            EntryField { id: repo; placeholderText:"owner/repository" }
            Chip { text:"Pin"; enabled:!deskHub.busy && !!repo.text; onClicked:deskHub.edit("pin",repo.text.trim()) }
        }
        Repeater {
            model:deskHub.data.pins || []
            delegate:ColumnLayout {
                id: pin
                required property string modelData
                Description { text:pin.modelData }
                Flow {
                    Layout.fillWidth:true
                    spacing:4
                    Chip { text:"Actions";visible:!root.hidden.includes("runs");enabled:root.session.verified&&!root.expired&&!root.session.busy;onClicked:deskHub.fetch("runs",pin.modelData) }
                    Chip { text:"Releases";visible:!root.hidden.includes("releases");enabled:root.session.verified&&!root.expired&&!root.session.busy;onClicked:deskHub.fetch("releases",pin.modelData) }
                    Chip { text:"Unpin";enabled:!root.session.busy;onClicked:deskHub.edit("unpin",pin.modelData) }
                }
            }
        }
    }
    Description {
        visible:!!root.session.updated
        text:"Cached · "+Math.max(0,Math.floor(root.clock-root.session.updated))+" s ago"
    }
    ListView {
        id: results
        objectName:"hub-results"
        Layout.fillWidth:true
        implicitHeight: Math.min(420,contentHeight)
        clip:true
        spacing:6
        model: root.session.rows || []
        delegate:Card {
            id: result
            required property var modelData
            width:results.width
            Title { text:result.modelData.title; wrapMode:Text.Wrap; Layout.fillWidth:true }
            Description { visible:!!text; text:result.modelData.detail || "" }
            Canvas {
                visible:!!result.modelData.days
                Layout.fillWidth:true
                implicitHeight:76
                ShellColors {id: palette}
                onPaint:{
                    const ctx=getContext("2d"),days=result.modelData.days||[],step=width/Math.max(1,Math.ceil(days.length/7))
                    ctx.clearRect(0,0,width,height)
                    for(let i=0;i<days.length;++i){
                        ctx.fillStyle=days[i]?palette.accent:palette.line
                        ctx.globalAlpha=days[i]?Math.min(1,0.3+days[i]/12):0.5
                        ctx.fillRect(Math.floor(i/7)*step,(i%7)*10,Math.max(1,step-1),8)
                    }
                }
            }
            Chip { visible:!!result.modelData.link; text:"Open"; onClicked:deskHub.open("link",result.modelData.link) }
        }
    }
}

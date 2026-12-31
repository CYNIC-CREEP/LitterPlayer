import QtQuick
import QtQuick.Window
import QtQuick.Effects
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import Litter

Window {
    id: win
    minimumWidth: 640; minimumHeight: 360
    Component.onCompleted: {
        // Only the initial window uses 16:9. Later sizes belong to the user
        // and the window manager, including the full native monitor height.
        const initialWidth=Math.round(Math.min(1120,Screen.desktopAvailableWidth*.86))
        width=initialWidth
        height=Math.round(initialWidth*9/16)
        windowMode.open(win,videoSurface)
    }
    title: player.demo ? "LitterPlayer" : player.title + " — LitterPlayer"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowMinMaxButtonsHint
    property bool nativeCorners:false
    color:nativeCorners?"#070810":"transparent"
    readonly property color accent: "white"
    readonly property bool compact: width < 850
    // The native visibility enum can change more than once during a resize.
    // Commit each requested mode once, after the geometry change succeeds.
    property int displayMode:Window.Windowed
    property bool switchingMode:false
    property int queuedMode:-1
    onSwitchingModeChanged: {
        if(!switchingMode && queuedMode!==-1){
            const next=queuedMode
            queuedMode=-1
            changeMode(next)
        }
    }
    readonly property bool full:displayMode===Window.FullScreen
    readonly property bool maximized:displayMode===Window.Maximized
    property int returnMode:Window.Windowed
    property bool filmOnly: false
    readonly property Item film: videoSurface
    property bool pinned: false
    property bool inSettings: false
    property bool returnToPlay: false
    property bool idle: false
    property bool keyboard: false
    property bool scrubbing: false
    property string pane: ""
    property string note: ""
    readonly property bool moving: player.motion && !keyboard && !switchingMode
    readonly property bool controls: pane!=="" || scrubbing || dragging.containsDrag ||
                                     (!filmOnly && (!idle || player.paused || !player.autoHide))
    // Normal idle fades remain independent of window geometry. A window
    // change cancels any running fade and starts with the final UI state.
    property real chrome:1
    Ease { id:chromeFade;target:win;property:"chrome";ms:180 }
    function syncChrome() {
        chromeFade.stop()
        const endpoint=controls?1:0
        if(moving && chrome!==endpoint){
            chromeFade.to=endpoint
            chromeFade.start()
        }else chrome=endpoint
    }
    onControlsChanged:syncChrome()
    readonly property int pad: compact ? 21 : 27
    function time(value) {
        const s=Math.max(0,Math.floor(value)), h=Math.floor(s/3600)
        return (h ? h+":" : "") + ("0"+Math.floor(s/60)%60).slice(-2)+":"+("0"+s%60).slice(-2)
    }
    // A manual hide outlives hover, pause and focus changes. Auto-hide does not.
    function activity() {
        if (filmOnly) return
        idle=false
        hideTimer.restart()
    }
    function showControls(show) {
        filmOnly=!show
        if(show) activity()
        else {
            hideTimer.stop()
            pane=""
            note=""
        }
    }
    function clickVideo() { showControls(!controls) }
    onFullChanged:showControls(!full)
    function notify(text) { note=text; feedback.restart() }
    function panel(name) {
        showControls(true)
        if(name==="queue" && pane!==name) player.readFolder()
        pane=pane===name ? "" : name
        activity()
    }
    function showSettings() {
        if (inSettings) return
        showControls(true)
        pane=""
        returnToPlay=player.ready&&!player.paused&&!player.ended
        if(returnToPlay) player.pauseForSettings(true)
        inSettings=true
        preferences.forceActiveFocus()
    }
    function closeSettings() {
        inSettings=false
        if(returnToPlay) player.pauseForSettings(false)
        returnToPlay=false
        activity()
    }
    function pinWindow() {
        pinned=!pinned
        flags=pinned ? flags|Qt.WindowStaysOnTopHint : flags & ~Qt.WindowStaysOnTopHint
        activity()
    }
    function openFile() { showControls(true);pane=""; fileBox.open() }
    function changeMode(mode) {
        if(switchingMode){queuedMode=mode;return}
        if(displayMode===mode)return
        switchingMode=true
        const previous=displayMode
        const hidden=filmOnly
        note=""
        displayMode=mode
        activity()
        syncChrome()
        if(!windowMode.change(win,mode)){
            displayMode=previous
            showControls(!hidden)
            syncChrome()
            switchingMode=false
        }
    }
    function maximize() {
        changeMode(full?returnMode:maximized?Window.Windowed:Window.Maximized)
    }
    function toggleFull() {
        if(!full)returnMode=displayMode
        changeMode(full?returnMode:Window.FullScreen)
    }
    function key(action) { keyboard=true; keyReset.restart(); action() }
    function adjust(delta) {
        player.volume=Math.min(100,Math.max(0,player.volume + delta))
        if(volumePopup.expanded || volHover.hovered)volumePopup.keepOpen()
        notify("音量  " + player.volume + "%")
    }
    function jump(by) {
        player.seek(player.position+by)
        activity()
    }
    function playback() { player.toggle(); activity() }
    function silence() {
        if (player.volume===0) player.volume=50
        else player.muted=!player.muted
    }
    onActiveChanged: if (active) { player.updateMotion(); activity() }
    Timer { id: keyReset; interval: 60; onTriggered: win.keyboard=false }
    Timer { id: feedback; interval: 1600; onTriggered: win.note="" }
    Timer { id: hideTimer; interval: 2200; running: true; onTriggered: {
        if (fileBox.visible || win.scrubbing || volumePopup.expanded || win.pane!=="") restart()
        else win.idle=true
    }}
    Connections {
        target: player
        function onMessage(text) { win.notify(text) }
        function onStatusChanged() { if (player.paused) win.activity() }
        function onMediaChanged() { if (!player.ready) win.activity() }
    }
    FileDialog {
        id: fileBox
        title: "打开视频"
        nameFilters: ["视频文件 ("+player.formats.map(f=>"*."+f).join(" ")+")","所有文件 (*)"]
        onAccepted: player.openUrl(selectedFile)
    }
    Shortcut { enabled:!win.inSettings; sequence: StandardKey.Open; onActivated: win.key(win.openFile) }
    Shortcut { enabled:!win.inSettings; sequence: "Space"; onActivated: win.key(win.playback) }
    Shortcut { enabled:!win.inSettings; sequence: "F"; autoRepeat:false; onActivated: win.key(win.toggleFull) }
    Shortcut { enabled:!win.inSettings; sequence: "F11"; autoRepeat:false; onActivated: win.key(win.toggleFull) }
    Shortcut { sequence: "Esc"; autoRepeat:false; onActivated: win.key(function(){ if(win.inSettings) win.closeSettings(); else if(win.pane) win.pane=""; else if(win.full)win.changeMode(win.returnMode); else if(!win.controls)win.showControls(true) }) }
    Shortcut { enabled:!win.inSettings; sequence: "M"; onActivated: win.key(win.silence) }
    Shortcut { enabled:!win.inSettings; sequence: "Left"; onActivated: win.key(()=>win.jump(-5)) }
    Shortcut { enabled:!win.inSettings; sequence: "Right"; onActivated: win.key(()=>win.jump(5)) }
    Shortcut { enabled:!win.inSettings; sequence: "Up"; onActivated: win.key(()=>win.adjust(5)) }
    Shortcut { enabled:!win.inSettings; sequence: "Down"; onActivated: win.key(()=>win.adjust(-5)) }
    Shortcut { enabled:!win.inSettings; sequence: ","; onActivated: win.key(()=>player.step(false)) }
    Shortcut { enabled:!win.inSettings; sequence: "."; onActivated: win.key(()=>player.step(true)) }
    Shortcut { enabled:!win.inSettings; sequence: "S"; onActivated: win.key(()=>player.screenshot()) }
    Shortcut { enabled:!win.inSettings; sequence: "Ctrl+H"; onActivated: win.key(()=>win.panel("history")) }

    Shortcut { sequence:"Ctrl+,";onActivated:win.key(()=>win.inSettings?win.closeSettings():win.showSettings()) }
    Shortcut { enabled:!win.inSettings;sequence:"Ctrl+L";onActivated:win.key(()=>win.panel("queue")) }
    Shortcut { enabled:!win.inSettings;sequence:"Ctrl+Left";onActivated:win.key(()=>player.playAt(player.currentIndex-1)) }
    Shortcut { enabled:!win.inSettings;sequence:"Ctrl+Right";onActivated:win.key(()=>player.playAt(player.currentIndex+1)) }

    readonly property int corner: (full||maximized)?0:(nativeCorners?8:11)
    Rectangle {
        id: windowMask
        anchors.fill:parent; radius:win.corner; visible:false
        layer.enabled:!win.nativeCorners;layer.smooth:true;antialiasing:true
    }
    Rectangle {
        anchors.fill: parent
        color:"#070810"
        layer.enabled:!win.nativeCorners
        layer.effect:MultiEffect {
            maskEnabled:true
            maskSource:windowMask
            maskThresholdMin:0.5;maskSpreadAtMin:1
        }
    VideoSurface {
        id:videoSurface
        // Reuse the same decoded picture when the native window changes.
        textureFollowsItemSize:false
        anchors.centerIn:parent;anchors.alignWhenCentered:false
        readonly property real pictureAspect:player.pictureSize.width/player.pictureSize.height
        width:Math.min(parent.width,parent.height*pictureAspect)
        height:width/pictureAspect
        smooth:true
    }
    Item {
    anchors.fill:parent;enabled:!win.inSettings;visible:preferences.opacity<1
    HoverHandler {
        property point lastPosition: Qt.point(-1,-1)
        onPointChanged: {
            const p=point.position
            if (p.x===lastPosition.x && p.y===lastPosition.y) return
            lastPosition=p
            win.activity()
        }
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.ArrowCursor
        hoverEnabled:true
        objectName:"videoClicks"
        onClicked: mouse => { if(mouse.button===Qt.RightButton) win.panel("more"); else win.clickVideo() }
        onWheel: wheel=>win.adjust(wheel.angleDelta.y>0?5:-5)
    }
    Rectangle {
        objectName:"headerBar";visible:opacity>0
        width:parent.width;height:win.compact?78:100
        opacity:win.chrome;enabled:win.controls
        gradient: Gradient {
            GradientStop{position:0;color:"#cf060814"}
            GradientStop{position:.38;color:"#74060814"}
            GradientStop{position:1;color:"#00060814"}
        }
        Item {
            width:parent.width;height:win.compact?54:62
            MouseArea {
                anchors.fill:parent
                enabled:!win.full
                onPressed:win.startSystemMove()
                onDoubleClicked:win.maximize()
            }
            Row {
                x:win.pad-3;anchors.verticalCenter:parent.verticalCenter;spacing:9
                Image {source:"qrc:/assets/app.png";width:28;height:28;mipmap:true}
                Text {
                    text:player.demo?"LitterPlayer":player.title
                    font.family:player.demo?"Segoe UI":Qt.application.font.family
                    font.pixelSize:17;font.weight:Font.DemiBold
                    font.letterSpacing:player.demo?-.2:0;color:"#f7ffffff"
                    width:Math.min(implicitWidth,win.width-420);elide:Text.ElideMiddle
                    anchors.verticalCenter:parent.verticalCenter
                }
            }
            Row {
                id:actions
                anchors.right:parent.right;anchors.rightMargin:win.compact?10:14
                anchors.verticalCenter:parent.verticalCenter;spacing:4
                FocusLens {
                    buttons:[openTool,queueTool,pinTool,moreTool].concat(windowTools.lensButtons)
                }
                Tool {
                    id:openTool;sharedLens:true;objectName:"openButton";glyph:"folder";hint:"打开视频  Ctrl+O";iconSize:22
                    onClicked:win.openFile()
                }
                Tool {
                    id:queueTool;sharedLens:true;objectName:"queueButton";glyph:"queue";iconSize:22;hint:"播放列表  Ctrl+L"
                    lit:win.pane==="queue"
                    onClicked:win.panel("queue")
                }
                Tool {
                    id:pinTool;sharedLens:true;objectName:"pinButton";glyph:"pin";iconSize:22
                    hint:win.pinned?"取消置顶":"窗口置顶"
                    lit:win.pinned
                    angle:win.pinned?13:39
                    Accessible.checkable:true;Accessible.checked:win.pinned
                    onClicked:win.pinWindow()
                }
                Tool {
                    id:moreTool;sharedLens:true;objectName:"moreButton";glyph:"more";hint:"更多";iconSize:21
                    angle:win.pane && win.pane!=="speed" && win.pane!=="queue"?90:0;onClicked:win.panel("more")
                }
                Item {
                    width:14;height:36;visible:!win.full
                    Rectangle {anchors.centerIn:parent;width:1;height:14;color:"#38ffffff"}
                }
                WindowButtons {id:windowTools;host:win}
            }
        }
    }
    Rectangle {
        anchors.bottom:parent.bottom
        objectName:"footerBar";visible:opacity>0
        width:parent.width;height:win.compact?118:152
        enabled:win.controls;opacity:win.chrome
        gradient: Gradient {
            GradientStop{position:0;color:"#00060912"}
            GradientStop{position:.56;color:"#7c060912"}
            GradientStop{position:1;color:"#da060912"}
        }
        Item {
            anchors.bottom:parent.bottom;width:parent.width;height:win.compact?77:88
            transform: Translate {
                y:8*(1-win.chrome)
            }
            Rail {
                id:scrub;objectName:"timeline";timeline:true;visible:player.duration>0;x:win.pad;width:parent.width-win.pad*2
                anchors.bottom:bottom.top;anchors.bottomMargin:win.compact?0:2
                value:player.duration>0?player.position/player.duration:0
                tint:win.accent;tip:win.time(hoverValue*player.duration)
                showTip:!volumePopup.visible || dragging || hoverValue*width>volumePopup.width+36
                onChanged:v=>player.seek(v*player.duration)
                onDraggingChanged:win.scrubbing=dragging
            }
            Item {
                id:bottom;anchors.bottom:parent.bottom;anchors.bottomMargin:win.compact?9:14
                width:parent.width;height:44
                Item {
                    anchors.centerIn: parent
                    width: playGroup.width; height:44
                    // Disabled end buttons must not let a click reach the video.
                    MouseArea { anchors.fill:parent }
                    Row {
                        id:playGroup
                        anchors.centerIn:parent;spacing:win.compact?5:11
                        Tool {
                            objectName:"previousButton";hint:"上一个视频  Ctrl+←"
                            width:40;height:40;anchors.verticalCenter:parent.verticalCenter
                            glyph:"next";flip:true;iconSize:22
                            enabled:player.currentIndex>0
                            ink:enabled?"white":"#c0c2c9"
                            onClicked:player.playAt(player.currentIndex-1)
                        }
                        Tool {
                            objectName:"playButton";main:true;width:44;height:44
                            hint:player.paused?"播放  空格":"暂停  空格"
                            animate:win.moving;glyph:player.paused?"play":"pause";iconSize:28
                            onClicked:win.playback()
                        }
                        Tool {
                            objectName:"nextButton";hint:"下一个视频  Ctrl+→"
                            width:40;height:40;anchors.verticalCenter:parent.verticalCenter
                            glyph:"next";iconSize:22
                            enabled:player.currentIndex>=0 && player.currentIndex+1<player.playlist.length
                            ink:enabled?"white":"#c0c2c9"
                            onClicked:player.playAt(player.currentIndex+1)
                        }
                    }
                }
                Row {
                    id:leftControls;x:win.pad-9;spacing:6;anchors.verticalCenter:parent.verticalCenter
                    Item {
                        id:audio;width:36;height:36
                        HoverHandler{id:volHover;onHoveredChanged:volumePopup.hover(hovered)}
                        Tool {
                            id:sound;objectName:"volumeButton";glyph:player.muted||player.volume===0?"muted":"speaker";iconSize:22
                            hint:"静音  M";onClicked:{win.silence();volumePopup.keepOpen()}
                        }
                    }
                    Text {
                        anchors.verticalCenter:parent.verticalCenter
                        objectName:"elapsedLabel";text:win.time(player.duration>0?scrub.position*player.duration:player.position)
                        color:"white";font.pixelSize:15;font.family:"Segoe UI";font.weight:Font.DemiBold
                    }
                    Text {visible:player.duration>0;anchors.verticalCenter:parent.verticalCenter;text:"/";color:"#87ffffff";font.pixelSize:15}
                    Text {visible:player.duration>0;anchors.verticalCenter:parent.verticalCenter;text:win.time(player.duration);color:"#bdffffff";font.pixelSize:15;font.family:"Segoe UI"}
                }
                Row {
                    anchors.right:parent.right;anchors.rightMargin:win.pad-8;spacing:7;anchors.verticalCenter:parent.verticalCenter
                    Tool {objectName:"speedButton";text:(Number.isInteger(player.speed)?player.speed.toFixed(1):player.speed)+"×";width:54;hint:"播放速度";onClicked:win.panel("speed")}
                    Tool {objectName:"fullscreenButton";animate:false;glyph:win.full?"exit":"full";hint:win.full?"退出全屏  F":"全屏  F";iconSize:22;onClicked:win.toggleFull()}
                }
            }
            // Align the zero end of the volume rail with the speaker, keeping
            // both the glass and its shadow inside the window at any scale.
            Item {
                id:volumePopup;objectName:"volumePopup"
                x:leftControls.x
                width:volumeRail.width+audio.width;height:audio.height
                anchors.bottom:scrub.top;anchors.bottomMargin:9
                readonly property bool available:!win.switchingMode && win.controls && !win.pane && !win.inSettings && !scrub.dragging
                property bool hovering:false
                readonly property bool expanded:available && (hovering || hold.running || volumeRail.dragging)
                // Briefly bridge the gap between speaker and slider on pure hover.
                // A click or edit keeps the slider open for 1.5 seconds after release.
                function hover(inside) {
                    if(inside && available) {
                        gap.stop()
                        hovering=true
                    } else if(hovering) gap.restart()
                }
                function keepOpen() {
                    if(available)hold.restart()
                }
                onAvailableChanged:if(!available){
                    gap.stop()
                    hold.stop()
                    hovering=false
                }
                Timer {id:gap;interval:380;onTriggered:if(!volHover.hovered && !volumeHover.hovered)volumePopup.hovering=false}
                Timer {id:hold;interval:1500;onTriggered:volumePopup.hovering=false}
                opacity:expanded?1:0
                visible:opacity>0
                enabled:expanded
                Behavior on opacity {enabled:!win.switchingMode;Ease {ms:150}}
                Glass {anchors.fill:parent;transmission:.47}
                HoverHandler{id:volumeHover;onHoveredChanged:volumePopup.hover(hovered)}
                MouseArea {
                    anchors.fill:parent
                    onClicked:volumePopup.keepOpen()
                    onWheel:wheel=>win.adjust(wheel.angleDelta.y>0?5:-5)
                }
                Rail {
                    id:volumeRail;objectName:"volumeRail";width:90;anchors.centerIn:parent
                    value:player.muted?0:player.volume/100;tint:"white";tip:Math.round(hoverValue*100)+"%"
                    onChanged:v=>{player.volume=Math.round(v*100);volumePopup.keepOpen()}
                }
            }
        }
    }
    MouseArea {anchors.fill:parent; visible:win.pane!=="";onClicked:win.pane=""}
    Panels { id:panels; host:win }
    }
    SettingsPage { id:preferences; anchors.fill:parent;host:win }

    Rectangle {
        anchors.horizontalCenter:parent.horizontalCenter;y:win.height-(win.inSettings?74:148)
        width:tipText.implicitWidth+36;height:42;radius:21;color:"#eb161722";border.color:"#30ffffff"
        opacity:win.note?1:0;visible:opacity>0
        Behavior on opacity {enabled:win.moving;Ease{ ms:150 }}
        Text {id:tipText;anchors.centerIn:parent;color:"white";font.pixelSize:16;text:win.note}
    }
    DropArea {
        id: dragging
        enabled: !win.inSettings
        anchors.fill:parent
        onDropped:drop=>{ if(drop.hasUrls && drop.urls.length){win.pane="";player.openUrl(drop.urls[0]);drop.acceptProposedAction()} }
        Rectangle {
            anchors.fill:parent;anchors.margins:10;radius:18;color:"#c4111422";border.width:2;border.color:win.accent
            opacity:dragging.containsDrag?1:0;visible:opacity>0
            Behavior on opacity {Ease{ms:150}}
            Column {anchors.centerIn:parent; spacing:16
                Glyph {name:"folder";ink:win.accent;size:42;anchors.horizontalCenter:parent.horizontalCenter}
                Text {text:"松开即可播放";color:"white";font.pixelSize:20;font.bold:true}
            }
        }
    }
    Rectangle {
        anchors.fill:parent;radius:win.corner;color:"transparent"
        border.width:win.corner?1:0;border.color:"#22ffffff"
    }
    }
    Repeater {
        model:[1,2,4,8,3,5,10,12]
        MouseArea {
            required property int modelData
            readonly property int e:modelData
            enabled:!win.full&&!win.maximized
            width:e&6?6:win.width-12;height:e&9?6:win.height-12
            x:e&2?0:e&4?win.width-6:6;y:e&1?0:e&8?win.height-6:6
            cursorShape:e===3||e===12?Qt.SizeFDiagCursor:e===5||e===10?Qt.SizeBDiagCursor:e&6?Qt.SizeHorCursor:Qt.SizeVerCursor
            onPressed:win.startSystemResize(e)
        }
    }
}

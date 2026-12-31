import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: panel
    required property var host
    property string current:"more"
    property bool open:host.pane!=="" && !host.inSettings
    readonly property bool nested:current==="history" || current==="tracks"
    property bool above:!speed
    property bool speed:current==="speed"
    readonly property color accent:host.accent
    Connections {
        target:panel.host
        function onPaneChanged() { if(panel.host.pane)panel.current=panel.host.pane }
    }
    readonly property int headerHeight:54
    readonly property int menuInset:10
    readonly property int actionHeight:48
    readonly property int menuHeight:headerHeight+1+menuInset*2+4*actionHeight
    readonly property bool playlist:current==="queue"
    readonly property int rows: Math.min(Math.max(1,player.playlist.length),
        Math.max(1,Math.floor((host.height-155)/50)))
    width:speed?178:playlist?Math.min(388,host.width-40):336
    height:playlist ? rows*50+72 : Math.min(host.height-(above?76:124),current==="more"?menuHeight:current==="history"?350:speed?356:Math.max(180,126+player.tracks.length*48))
    x:host.width-width-18
    y:above?host.compact?52:63:host.height-height-(host.compact?64:80)
    color:"transparent";radius:21
    Glass { anchors.fill:parent; radius:panel.radius;tone:"#0e101b";transmission:.19 }
    transformOrigin:above?Item.TopRight:Item.BottomRight
    transform:Translate {
        x:panel.host.moving && panel.nested?-4:0
        Behavior on x {Ease {ms:180}}
    }
    opacity:open?1:0;scale:!host.moving||open?1:.95
    visible:opacity>0;enabled:open
    Behavior on opacity {enabled:host.moving;Ease {ms:panel.open?200:150}}
    Behavior on scale {enabled:host.moving;Ease {ms:panel.open?200:150}}
    MouseArea {anchors.fill:parent;acceptedButtons:Qt.AllButtons;onWheel:wheel=>wheel.accepted=true}
    Text {
        id:heading;objectName:"panelHeading"
        x:panel.nested?52:20
        // Centre the visible glyphs between the top edge and the rule. Font
        // line boxes reserve unequal space for ascenders and descenders.
        TextMetrics {id:inkBox;font:heading.font;text:heading.text}
        y:(panel.headerHeight-inkBox.tightBoundingRect.height)/2
          - inkBox.tightBoundingRect.y - baselineOffset + .5/Screen.devicePixelRatio
        text:({"queue":"播放列表","more":"更多","history":"最近播放","speed":"播放速度","tracks":"音轨与字幕"})[panel.current]
        color:"white";font.pixelSize:19;font.weight:Font.DemiBold
    }
    Tool {
        x:10;y:(panel.headerHeight-height)/2;visible:panel.nested;glyph:"back";iconSize:19
        width:32;height:32;lens:true;hint:"返回";onClicked:panel.host.pane="more"
    }
    Tool {
        anchors.right:parent.right;anchors.rightMargin:11;y:(panel.headerHeight-height)/2;width:32;height:32;lens:true
        glyph:"close";iconSize:18;hint:"关闭  Esc";onClicked:panel.host.pane=""
    }
    Text {
        visible:panel.playlist;color:"#c7c8d7";font.family:"Segoe UI";font.pixelSize:16
        anchors.right:parent.right;anchors.rightMargin:58;y:(panel.headerHeight-height)/2
        text:(player.currentIndex+1)+" / "+player.playlist.length
    }
    Rectangle{objectName:"panelDivider";x:18;y:panel.headerHeight;width:parent.width-36;height:1;color:"#19ffffff"}
    component Entry: Dew {
        id:entry
        property string glyph
        property bool artwork:false
        property string label
        property bool chosen:false
        property string sub:""
        property bool toggle:false
        property int rightSpace:18
        width:panel.width-2*panel.menuInset;height:panel.actionHeight
        hoverEnabled:true;focusPolicy:Qt.TabFocus;Accessible.name:label
        background:RowGlass {control:entry;selected:entry.chosen&&!entry.toggle}
        contentItem:Item {
            Item {
                x:6;anchors.verticalCenter:parent.verticalCenter;width:32;height:32;visible:entry.glyph!==""
                Loader {
                    active:entry.artwork
                    anchors.centerIn:parent
                    sourceComponent:SettingsIcon {
                        symbol:entry.glyph;control:entry;width:22
                    }
                }
                Glyph {
                    name:entry.artwork?"":entry.glyph;anchors.centerIn:parent;size:19
                    ink:panel.accent
                    scale:1+entry.ripple*.08
                }
            }
            Column {
                anchors.verticalCenter:parent.verticalCenter;x:entry.glyph?50:12;spacing:2
                width:parent.width-x-entry.rightSpace-(entry.toggle?30:0)
                Text {width:parent.width;elide:Text.ElideMiddle;text:entry.label;color:entry.chosen&&!entry.toggle?panel.accent:"white";font.pixelSize:16}
                Text {width:parent.width;elide:Text.ElideMiddle;visible:entry.sub!=="";text:entry.sub;color:"#a1a3b5";font.pixelSize:15}
            }
            Glyph {visible:entry.chosen&&!entry.toggle;name:"check";size:19;anchors.right:parent.right;anchors.rightMargin:10;anchors.verticalCenter:parent.verticalCenter;ink:panel.accent}
            Rectangle {
                visible:entry.toggle;anchors.right:parent.right;anchors.rightMargin:10;anchors.verticalCenter:parent.verticalCenter
                width:38;height:22;radius:11;color:entry.chosen?panel.accent:"#515361"
                Behavior on color {ColorAnimation {duration:150}}
                Rectangle {
                    x:3;y:3;width:16;height:16;radius:8;color:entry.chosen?"#242029":"white"
                    transform:Translate{x:entry.chosen?16:0;Behavior on x{Ease{ms:150}}}
                }
            }
        }
        HoverHandler {cursorShape:Qt.PointingHandCursor}
    }
    Column {
        x:panel.menuInset;y:panel.headerHeight+1+panel.menuInset
        width:parent.width-2*x;visible:panel.current==="more"
        Entry {artwork:true;objectName:"historyButton";glyph:"history";label:"最近播放";onClicked:panel.host.pane="history"}
        Entry {artwork:true;objectName:"cameraButton";glyph:"camera";label:"保存当前帧";onClicked:{panel.host.pane="";player.screenshot()}}
        Entry {artwork:true;objectName:"tracksButton";glyph:"tracks";label:"字幕与音轨";onClicked:panel.host.pane="tracks"}
        Entry {artwork:true;objectName:"settingsButton";glyph:"menuSettings";label:"设置";onClicked:panel.host.showSettings()}
    }
    ListView {
        id:queueView
        visible:panel.playlist
        x:10;y:62;width:parent.width-20;height:panel.rows*50
        model:visible ? player.playlist : []
        currentIndex:player.currentIndex
        clip:true;boundsBehavior:Flickable.StopAtBounds;snapMode:ListView.SnapToItem
        highlightMoveDuration:panel.host.moving?160:0;highlightResizeDuration:0
        function reveal() {
            if (!visible || !panel.open || player.currentIndex<0) return
            positionViewAtIndex(player.currentIndex,ListView.Contain)
        }
        onVisibleChanged:if(visible)Qt.callLater(reveal)
        onCurrentIndexChanged:if(visible)Qt.callLater(reveal)
        Connections {
            target:panel
            function onOpenChanged(){if(panel.playlist && panel.open)Qt.callLater(queueView.reveal)}
        }
        ScrollBar.vertical:ScrollBar{width:5}
        delegate:Dew {
            id:clipRow;objectName:"queueRow"+index
            required property int index
            required property string modelData
            readonly property bool playing:index===player.currentIndex
            width:queueView.width;height:50
            focusPolicy:Qt.TabFocus;hoverEnabled:true;Accessible.name:modelData
            onClicked:{player.playAt(index);panel.host.pane=""}
            background:RowGlass {control:clipRow;selected:clipRow.playing}
            contentItem:Item{
                Glyph {name:player.paused?"pause":"equalizer";ink:panel.accent;size:21;visible:clipRow.playing;x:12;anchors.verticalCenter:parent.verticalCenter}
                Text {
                    width:40;x:2;horizontalAlignment:Text.AlignHCenter;anchors.verticalCenter:parent.verticalCenter
                    visible:!clipRow.playing;text:clipRow.index+1;color:"#b5b6c8";font.pixelSize:16;font.family:"Segoe UI"
                }
                Text {
                    id:queueName;x:48;width:parent.width-x-14;anchors.verticalCenter:parent.verticalCenter
                    text:clipRow.modelData;elide:Text.ElideMiddle;color:clipRow.playing?panel.accent:"white"
                    font.pixelSize:16;font.weight:clipRow.playing?Font.DemiBold:Font.Normal
                }
            }
            ToolTip {
                visible:clipRow.hovered && queueName.truncated
                delay:500;timeout:3500
                width:Math.min(queueName.implicitWidth+30,queueView.width)
                contentItem:Text {text:clipRow.modelData;wrapMode:Text.WrapAnywhere;font.pixelSize:16;color:panel.accent}
                background:Rectangle{color:"#fa161722";radius:12;border.color:"#27ffffff"}
            }
            HoverHandler {cursorShape:Qt.PointingHandCursor}
        }
    }
    ListView {
        x:10;y:60;width:parent.width-20;height:parent.height-72;clip:true;opacity:panel.current==="history"?1:0;visible:opacity>0;enabled:panel.current==="history"
        Behavior on opacity {enabled:panel.host.moving;Ease{ms:150}}
        model:player.history;spacing:3;boundsBehavior:Flickable.StopAtBounds
        ScrollBar.vertical:ScrollBar{width:5}
        delegate:Entry {
            required property var modelData
            required property int index
            height:64;rightSpace:42;glyph:"film";label:modelData.name
            sub:panel.host.time(modelData.time)+" / "+panel.host.time(modelData.duration)
            onClicked:{player.open(modelData.path);panel.host.pane=""}
            Tool {anchors.right:parent.right;anchors.rightMargin:4;anchors.verticalCenter:parent.verticalCenter
                width:30;height:30;glyph:"close";hint:"仅移除此记录，保留文件";iconSize:17;onClicked:player.remove(parent.index)}
        }
        Column {
            anchors.centerIn:parent;visible:player.history.length===0;spacing:18
            Item {
                anchors.horizontalCenter:parent.horizontalCenter
                width:80;height:66
                Rectangle {
                    width:64;height:47; x:4;y:8;radius:12;rotation:-13
                    color:"#4b5363";border.color:"#828b9e"
                }
                Rectangle {
                    anchors.centerIn:parent;width:65;height:48;radius:12;rotation:5
                    gradient:Gradient {
                        GradientStop{position:0;color:"#788497"}
                        GradientStop{position:1;color:"#444b5c"}
                    }
                    Glyph {name:"play";size:25;anchors.centerIn:parent;ink:"white"}
                }
                Rectangle {
                    width:32;height:32;radius:16;x:49;y:35;color:"#191a26"
                    Glyph {name:"history";size:30;ink:"white";anchors.centerIn:parent}
                }
            }
            Text{text:"还没有播放记录";color:"#e2e2ee";font.pixelSize:17;anchors.horizontalCenter:parent.horizontalCenter}
            Dew {
                id:emptyOpen;objectName:"emptyOpen"
                anchors.horizontalCenter:parent.horizontalCenter
                width:emptyLabel.implicitWidth+38;height:44;hoverEnabled:true;focusPolicy:Qt.TabFocus
                Accessible.name:emptyLabel.text
                background:RowGlass {radius:18;control:emptyOpen;selected:true;magnify:.06}
                contentItem:Item {
                    Text {id:emptyLabel;text:"打开本地视频";anchors.centerIn:parent;color:panel.accent;font.pixelSize:16;font.weight:Font.DemiBold}
                }
                HoverHandler{cursorShape:Qt.PointingHandCursor}
                onClicked:panel.host.openFile()
            }
        }
    }
    ListView {
        x:10;y:60;width:parent.width-20;height:parent.height-72;clip:true;visible:panel.speed
        model:[0.5,0.75,1,1.25,1.5,1.75,2];boundsBehavior:Flickable.StopAtBounds
        delegate:Entry {
            required property real modelData
            label:modelData+"×";chosen:player.speed===modelData;height:Math.floor(ListView.view.height/7)
            onClicked:{player.speed=modelData;panel.host.pane=""}
        }
    }
    ListView {
        x:10;y:60;width:parent.width-20;height:parent.height-72;clip:true;opacity:panel.current==="tracks"?1:0;visible:opacity>0;enabled:panel.current==="tracks"
        Behavior on opacity {enabled:panel.host.moving;Ease{ms:150}}
        model:player.tracks;boundsBehavior:Flickable.StopAtBounds
        delegate:Entry {
            required property var modelData
            glyph:modelData.type==="sub"?"tracks":"speaker";label:modelData.name;chosen:modelData.selected;rightSpace:32
            onClicked:player.track(modelData.type,modelData.id)
        }
        footer:Entry {visible:player.tracks.some(t=>t.type==="sub");glyph:"tracks";label:"关闭字幕";onClicked:player.track("sub",0)}
        Text{anchors.centerIn:parent;visible:player.tracks.length===0;text:"该视频没有音轨或字幕";font.pixelSize:16;color:"#c9cbd8"}
    }
}


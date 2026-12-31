import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects

FocusScope {
    id: page
    required property var host
    property int tab:0
    readonly property bool tight:width<900 || height<555
    readonly property int side:tight?150:182
    readonly property int gutter:tight?16:22
    readonly property int sectionTop:tight?74:96
    readonly property int outer:gutter
    readonly property int body:16
    readonly property color accent:host.accent
    readonly property color paper:"#f5f4fb"
    readonly property color quiet:"#bfc1d2"
    readonly property color tile:"#242632"
    readonly property int rowHeight:tight?46:56
    objectName:"settingsPage"
    readonly property bool showFormats:visible && tab===2 && Qt.platform.os==="windows"
    property var activeFormats:[]
    property bool expanded:false
    readonly property int primaryCount:18
    function refreshFormats() {
        if(showFormats) activeFormats=player.defaultFormats()
    }
    onShowFormatsChanged: {
        if(showFormats)Qt.callLater(refreshFormats)
        else expanded=false
    }
    Connections {
        target:page.host
        function onActiveChanged(){
            if(page.host.active && page.showFormats)Qt.callLater(page.refreshFormats)
        }
    }
    enabled:host.inSettings
    opacity:enabled?1:0
    visible:opacity>0
    Behavior on opacity {enabled:page.host.moving;Ease{ms:page.enabled?200:150}}
    transform:Translate {
        x:page.host.moving && !page.enabled ? 18 : 0
        Behavior on x {Ease{ms:200}}
    }
    function select(i) {
        if(tab===i)return
        tab=i
        scroller.contentY=0
        if(host.moving)reveal.restart()
    }
    function scroll(by) {
        scroller.contentY=Math.max(0,Math.min(scroller.contentHeight-scroller.height,scroller.contentY+by))
    }
    Keys.onDownPressed:scroll(54)
    Keys.onUpPressed:scroll(-54)
    Keys.onPressed:event=>{
        if(event.key===Qt.Key_PageDown || event.key===Qt.Key_PageUp){
            scroll(scroller.height*(event.key===Qt.Key_PageDown ? .85 : -.85))
            event.accepted=true
        }
    }
    // Use the same material and live video texture as the More sheet.
    Glass {
        objectName:"settingsBackdrop"
        anchors.fill:parent; radius:page.host.corner
        tone:"#0e101b";transmission:.19
    }
    MouseArea {
        width:page.width;height:page.sectionTop-page.gutter
        onPressed:if(!page.host.full)page.host.startSystemMove()
        onDoubleClicked:page.host.maximize()
    }
    Rectangle {x:page.gutter;y:page.tight?50:59;width:page.width-2*x;height:1;color:"#19ffffff"}
    Item {
        x:page.outer;width:page.side;height:page.height
        Row {
            x:0;y:page.tight?8:11;spacing:12
            Tool {
                objectName:"backButton";glyph:"back";iconSize:17;hint:"返回播放  Esc"
                width:36;height:36;lens:true;onClicked:page.host.closeSettings()
            }
            Text {text:"设置";font.pixelSize:20;font.weight:Font.DemiBold;color:page.paper;anchors.verticalCenter:parent.verticalCenter}
        }
        Column {
            id:nav;y:page.sectionTop;width:parent.width;spacing:7
            Repeater {
                model:[["settings","常规"],["keys","快捷键"],["about","关于"]]
                delegate:Dew {
                    required property int index
                    required property var modelData
                    id:navItem
                    objectName:"settingsTab"+index
                    readonly property bool active:page.tab===index
                    width:nav.width;height:page.tight?44:49
                    focusPolicy:Qt.TabFocus;hoverEnabled:true;Accessible.name:modelData[1]
                    onClicked:page.select(index)
                    background:RowGlass {radius:14;control:navItem;selected:navItem.active}
                    contentItem:Item {
                        SettingsIcon {
                            id:navIcon;symbol:navItem.modelData[0];control:navItem
                            width:page.tight?21:23;x:page.tight?13:15
                            anchors.verticalCenter:parent.verticalCenter
                        }
                        Text {
                            anchors.left:navIcon.right;anchors.leftMargin:12
                            anchors.verticalCenter:parent.verticalCenter
                            text:navItem.modelData[1];font.pixelSize:page.body;font.weight:navItem.active?Font.DemiBold:Font.Normal
                            color:navItem.active?page.accent:page.paper
                        }
                    }
                    HoverHandler{cursorShape:Qt.PointingHandCursor}
                }
            }
        }
    }
    WindowButtons {
        id:windowTools
        host:page.host;anchors.right:parent.right;anchors.rightMargin:page.gutter-5;y:page.tight?8:11
        FocusLens { buttons:windowTools.lensButtons }
    }

    component Title:Text {
        width:parent.width;color:page.paper;font.pixelSize:18;font.weight:Font.DemiBold
        height:page.tight?36:44
    }
    component Group:Rectangle {
        default property alias rows:stack.data
        property int inset:6
        width:parent.width;height:stack.height+2*inset;radius:19
        color:"#74141623";border.color:"#17ffffff"
        Column {id:stack;x:parent.inset;y:parent.inset;width:parent.width-2*x}
    }
    component Divider:Rectangle {
        x:page.tight?48:53;height:1;width:parent.width-x-16;color:"#12ffffff"
    }
    component Option:Dew {
        id:option
        required property string label
        required property string symbol
        property bool chosen:false
        property bool toggleRow:true
        property bool sectionHeader:false
        // The three About actions own the card edges. Keep the 6 px inset
        // on their content only, leaving the glass and hit target full size.
        padding:toggleRow?0:6
        bottomPadding:sectionHeader?0:padding
        hoverEnabled:true;focusPolicy:Qt.TabFocus
        width:parent.width;height:page.rowHeight+topPadding+bottomPadding
        Accessible.name:label;Accessible.checkable:toggleRow;Accessible.checked:chosen
        background:RowGlass {
            control:option
            radius:option.toggleRow?13:19
            fillCard:!option.toggleRow
        }
        contentItem:Item {
            SettingsIcon {
                id:holder;symbol:option.symbol;control:option
                x:page.tight?12:15;width:page.tight?23:25
                anchors.verticalCenter:parent.verticalCenter
            }
            Text {
                anchors.left:holder.right;anchors.leftMargin:13
                anchors.verticalCenter:parent.verticalCenter
                width:parent.width-x-(option.toggleRow?70:12)
                text:option.label;elide:Text.ElideRight;font.pixelSize:page.body;color:page.paper
            }
            Item {
                visible:option.toggleRow
                anchors.right:parent.right;anchors.rightMargin:15
                anchors.verticalCenter:parent.verticalCenter;width:43;height:25
                Rectangle {
                    anchors.fill:parent;radius:height/2
                    color:option.chosen?"#e1e6ef":"#515462"
                    border.color:"#22ffffff"
                    Behavior on color { ColorAnimation {duration:150} }
                }
                Rectangle {
                    x:3;anchors.verticalCenter:parent.verticalCenter
                    width:19;height:19;radius:10
                    gradient:Gradient{
                        GradientStop{position:0;color:option.chosen?"#464d5a":"#ffffff";Behavior on color {ColorAnimation{duration:140}}}
                        GradientStop{position:1;color:option.chosen?"#232734":"#dadde7";Behavior on color {ColorAnimation{duration:140}}}
                    }
                    transform:[
                        Scale {origin.x:9.5;origin.y:9.5;xScale:1+option.ripple*.16;yScale:1+option.ripple*.05},
                        Translate {x:option.chosen?18:0;Behavior on x{Ease{ms:200}}}
                    ]
                }
            }

        }
        HoverHandler{cursorShape:Qt.PointingHandCursor}
    }
    Flickable {
        id:scroller
        x:page.outer+page.side+page.gutter*1.5;y:page.sectionTop
        width:Math.min(940,parent.width-x-page.outer);height:parent.height-y
        clip:true;boundsBehavior:Flickable.StopAtBounds
        contentWidth:width;contentHeight:bodyColumn.height+page.gutter
        ScrollBar.vertical:ScrollBar{width:7}
        Column {
            id:bodyColumn
            width:scroller.width
            anchors.horizontalCenter:parent.horizontalCenter
            property real entered:1
            NumberAnimation {
                id:reveal;target:bodyColumn;property:"entered";from:0;to:1;duration:180
                easing.type:Easing.BezierSpline;easing.bezierCurve:[0.23,1,0.32,1,1,1]
            }
            opacity:.35+.65*entered
            transform:Translate {y:8*(1-bodyColumn.entered)}
            Column {
                visible:page.tab===0;width:parent.width
                Title {text:"播放与控制"}
                Group {
                    Option {objectName:"resumeSwitch";label:"继续上次播放位置";symbol:"resume";chosen:player.resume;onClicked:player.resume=!player.resume}
                    Divider{}
                    Option {objectName:"autoNextSwitch";label:"按文件夹顺序连播";symbol:"queue";chosen:player.autoNext;onClicked:player.autoNext=!player.autoNext}
                    Divider{}
                    Option {label:"循环播放当前视频";symbol:"loop";chosen:player.looping;onClicked:player.looping=!player.looping}
                    Divider{}
                    Option {label:"播放时自动隐藏控制栏";symbol:"screen";chosen:player.autoHide;onClicked:player.autoHide=!player.autoHide}
                }
            }
            Column {
                visible:page.tab===1;width:parent.width
                Title {text:"键盘操作"}
                Group {
                    Repeater {
                        model:[["打开视频","Ctrl + O"],["播放或暂停","空格"],["上一个或下一个视频","Ctrl + ← / →"],["前后跳转 5 秒","← / →"],["前后逐帧",",  /  ."],["调整音量","↑ / ↓"],["静音","M"],["切换全屏","F / F11"],["保存当前帧","S"],["播放列表","Ctrl + L"],["最近播放","Ctrl + H"],["设置","Ctrl + ,"],["返回","Esc"]]
                        Item {
                            required property int index
                            required property var modelData
                            width:parent.width;height:page.tight?42:48
                            Text {x:18;anchors.verticalCenter:parent.verticalCenter;text:parent.modelData[0];color:page.paper;font.pixelSize:page.body}
                            Rectangle {
                                anchors.right:parent.right;anchors.rightMargin:16;anchors.verticalCenter:parent.verticalCenter
                                radius:7;height:26;width:keyText.implicitWidth+19;color:"#333546";border.color:"#20ffffff"
                                Text {id:keyText;anchors.centerIn:parent;text:parent.parent.modelData[1];font.pixelSize:16;color:page.paper}
                            }
                            Rectangle {visible:parent.index>0;x:18;width:parent.width-36;height:1;color:"#17ffffff"}
                        }
                    }
                }
            }
            Column {
                visible:page.tab===2;width:parent.width
                Rectangle {
                    id:brand
                    width:parent.width;height:page.tight?72:82;radius:17
                    color:page.tile
                    Image {
                        id:art
                        anchors.right:parent.right;anchors.rightMargin:1;anchors.verticalCenter:parent.verticalCenter
                        height:parent.height-2;width:Math.min(parent.width*.49,height*3.9)
                        fillMode:Image.PreserveAspectCrop;mipmap:true
                        source:page.tab===2 && page.visible ? "qrc:/assets/coast.jpg" : ""
                        layer.enabled:visible
                        layer.effect:MultiEffect {maskEnabled:true;maskSource:artClip;maskThresholdMin:0.5;maskSpreadAtMin:1}
                        Rectangle {
                            anchors.fill:parent
                            gradient:Gradient {
                                orientation:Gradient.Horizontal
                                GradientStop {position:0;color:page.tile}
                                GradientStop {position:.38;color:"#8020212d"}
                                GradientStop {position:1;color:"#2520212d"}
                            }
                        }
                    }
                    Rectangle {
                        id:artClip;anchors.fill:art;radius:16;visible:false
                        layer.enabled:page.visible && page.tab===2;layer.smooth:true
                    }
                    Rectangle {anchors.fill:parent;radius:brand.radius;color:"transparent";border.color:"#19ffffff"}
                    Row {
                        x:14;spacing:12;anchors.verticalCenter:parent.verticalCenter
                        Image {source:"qrc:/assets/app.png";width:page.tight?48:54;height:width;mipmap:true;anchors.verticalCenter:parent.verticalCenter}
                        Column {
                            spacing:2;anchors.verticalCenter:parent.verticalCenter
                            Text {text:"LitterPlayer";font.family:"Segoe UI";font.pixelSize:21;font.weight:Font.DemiBold;color:page.paper}
                            Text {objectName:"versionLabel";text:player.version;font.family:"Segoe UI";font.pixelSize:13;color:"#c4c5d3"}
                        }
                    }
                }
                Item {width:1;height:16}
                Grid {
                    id:aboutActions
                    width:parent.width;columns:player.demo||width<555?1:2;spacing:14
                    readonly property int actionWidth:columns===1?width:Math.floor((width-spacing)/2)
                    Group {
                        inset:0;width:aboutActions.actionWidth
                        Option {objectName:"demoAction";label:"查看示例短片";symbol:"film";toggleRow:false;onClicked:{page.host.returnToPlay=false;page.host.closeSettings();player.open("")}}
                    }
                    Group {
                        inset:0;width:aboutActions.actionWidth;visible:!player.demo
                        Option {objectName:"folderAction";label:"打开视频所在文件夹";symbol:"folder";toggleRow:false;onClicked:player.showFolder()}
                    }
                }
                Column {
                    width:parent.width;visible:Qt.platform.os==="windows"
                    Item {width:1;height:page.tight?16:20}
                    Item {
                        width:parent.width;height:page.tight?36:44
                        Title {text:"文件关联"}
                        Dew {
                            id:formatToggle;objectName:"moreFormats"
                            anchors.right:parent.right; anchors.rightMargin:6
                            visible:player.formats.length>page.primaryCount
                            height:32; y:-3; width:toggleText.implicitWidth+20
                            text:page.expanded?"收起":"查看全部 "+player.formats.length+" 种"
                            Accessible.name:text
                            background:RowGlass {radius:10;control:formatToggle;selected:page.expanded}
                            contentItem:Text{
                                id:toggleText;text:parent.text;horizontalAlignment:Text.AlignHCenter
                                verticalAlignment:Text.AlignVCenter;font.pixelSize:15
                                color:parent.hovered?page.paper:page.quiet
                            }
                            onClicked:page.expanded=!page.expanded
                        }
                    }
                    Group {
                        inset:0
                        Option {
                            objectName:"defaultAppsRow";sectionHeader:true
                            label:"默认播放器";symbol:"player"
                            toggleRow:false
                            Accessible.description:"打开 Windows 默认应用设置"
                            onClicked:player.defaultApps()
                        }
                        Divider {objectName:"formatsDivider";x:page.tight?54:59;width:parent.width-x-22}
                        Grid {
                            id:formatsGrid
                            x:6;width:parent.width-2*x;columns:width<510?3:6;topPadding:8;bottomPadding:14
                            Repeater {
                                objectName:"formatEntries"
                                model:page.expanded ? player.formats : player.formats.slice(0,page.primaryCount)
                                Item {
                                    required property string modelData
                                    readonly property bool assigned:page.activeFormats.includes(modelData)
                                    width:Math.floor(formatsGrid.width/formatsGrid.columns);height:page.tight?32:34
                                    Row {
                                        anchors.centerIn:parent;spacing:5
                                        Glyph {visible:assigned;anchors.verticalCenter:parent.verticalCenter;name:"check";ink:page.accent;size:15}
                                        Text {text:modelData.toUpperCase();color:assigned?page.accent:page.quiet;font.family:"Segoe UI";font.pixelSize:16;font.weight:Font.DemiBold}
                                    }
                                }
                            }
                        }
                    }
                    Text {
                        topPadding:12;width:parent.width;color:page.quiet;wrapMode:Text.Wrap
                        font.pixelSize:15
                        text:player.registered?"点击「默认播放器」，在 Windows 设置中选择视频格式。":"安装 LitterPlayer 后，可在 Windows 设置中选择默认播放器。"
                    }
                }
            }
        }
    }
}

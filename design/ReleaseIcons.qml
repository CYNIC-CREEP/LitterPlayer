import QtQuick
import QtQuick.Window
import "ReleaseArt.js" as Art
Window {
    width:1200;height:644;visible:true
    Rectangle {
        id:sheet;anchors.fill:parent
        gradient:Gradient{ GradientStop{position:0;color:"#282b39"} GradientStop{position:1;color:"#131621"} }
        property var names:["history","camera","tracks","settings","film","folder"]
        component Label:Text {font.family:"DengXian";font.pixelSize:20;color:"#d6dae6";verticalAlignment:Text.AlignVCenter}
        Text{x:43;y:24;text:"LitterPlayer";font.family:"Segoe UI";font.pixelSize:27;font.weight:Font.DemiBold;color:"white"}
        Label{x:47;y:77;text:"银白玻璃";font.pixelSize:19;color:"#b2bbcf"}
        Label{x:236;y:35;text:"更多";font.bold:true;color:"white"}
        Label{x:861;y:35;text:"关于";font.bold:true;color:"white"}
        Repeater {
            model:["最近播放","保存当前帧","字幕与音轨","设置","示例短片","视频文件夹"]
            Label{required property int index;required property var modelData
                x:210+150*index+(index>3?26:0);y:78;width:150;text:modelData;horizontalAlignment:Text.AlignHCenter
                font.pixelSize:18;color:"#c8cede"}
        }
        Column {
            x:25;y:124;spacing:14
            Repeater{
                model:["圆角线条","柔光实心","双层透叠"]
                Rectangle {
                    id:group
                    required property int index
                    required property string modelData
                    width:1150;height:151;radius:23
                    gradient:Gradient{GradientStop{position:0;color:"#1dffffff"} GradientStop{position:1;color:"#0fffffff"}}
                    border.color:"#1fffffff"
                    Text{x:24;anchors.verticalCenter:parent.verticalCenter;text:"ABC".charAt(group.index);color:"white";font.family:"Segoe UI";font.pixelSize:34;font.bold:true}
                    Label{x:76;anchors.verticalCenter:parent.verticalCenter;text:group.modelData;font.pixelSize:21;color:"#f2f4fa";font.bold:true}
                    Rectangle{x:796;anchors.verticalCenter:parent.verticalCenter;width:1;height:103;color:"#28ffffff"}
                    Repeater {
                        model:6
                        Item {
                            required property int index
                            x:185+index*150+(index>3?26:0);width:150;height:parent.height
                            property string url:Art.url(group.index,sheet.names[index])
                            Image {anchors.horizontalCenter:parent.horizontalCenter;y:24;source:parent.url;width:55;height:55;sourceSize:Qt.size(168,168);mipmap:true}
                            Image {anchors.horizontalCenter:parent.horizontalCenter;y:101;source:parent.url;width:parent.index>3?26:22;height:width;sourceSize:Qt.size(96,96);mipmap:true}
                        }
                    }
                }
            }
        }
    }
    Timer{running:true;interval:450;onTriggered:sheet.grabToImage(result=>{console.log(result.saveToFile("design/release-icons.png"));Qt.quit()})}
}

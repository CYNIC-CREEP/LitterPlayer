import QtQuick
import QtQuick.Window
import "../ui/IconSets.js" as Art
Window {
    width:1120;height:686
    visible:true;color:"#181a26"
    Rectangle {
        id:sheet;anchors.fill:parent;color:"#191b29"
        property var names:["resume","queue","loop","screen","windows"]
        property var colors:["#ffb584","#9fcbff","#83e0c6","#c6b4ff","#90c5ff"]
        Text{x:42;y:30;text:"LitterPlayer";font.family:"Segoe UI";font.pixelSize:28;font.bold:true;color:"#fff2ea"}
        Text{x:42;y:79;text:"设置图标";font.family:"DengXian";font.pixelSize:19;color:"#abaec1"}
        Repeater {
            model:["断点续播","顺序连播","单片循环","隐藏控件","默认播放器"]
            Text {required property int index;required property var modelData
                x:248+index*166;y:74;width:166;text:modelData;horizontalAlignment:Text.AlignHCenter
                font.family:"DengXian";font.pixelSize:20;color:"#d0d2df"}
        }
        Column {
            y:124;x:26;spacing:14
            Repeater {
                model:["柔弧线条","圆润实心","轻透双色","极简符号"]
                Rectangle {
                    id:group
                    required property int index
                    required property string modelData
                    width:1068;height:123;radius:20;color:"#262938";border.color:"#13ffffff"
                    Text{x:22;anchors.verticalCenter:parent.verticalCenter;text:"ABCD".charAt(group.index);font.family:"Segoe UI";font.pixelSize:30;font.bold:true;color:"#ffb484"}
                    Text{x:75;anchors.verticalCenter:parent.verticalCenter;text:group.modelData;font.family:"DengXian";font.pixelSize:21;font.weight:Font.DemiBold;color:"#f3f4fb"}
                    Rectangle {x:217;anchors.verticalCenter:parent.verticalCenter;height:56;width:1;color:"#24ffffff"}
                    Repeater {
                        model:5
                        Image {required property int index
                            width:47;height:47;sourceSize:Qt.size(150,150);mipmap:true
                            anchors.verticalCenter:parent.verticalCenter
                            x:222+166*index+(166-width)/2
                            source:Art.url(group.index,sheet.names[index],sheet.colors[index])
                        }
                    }
                }
            }
        }
    }
    Timer {running:true;interval:430;onTriggered:sheet.grabToImage(result=>{console.log(result.saveToFile("design/settings-options.png"));Qt.quit()})}
}

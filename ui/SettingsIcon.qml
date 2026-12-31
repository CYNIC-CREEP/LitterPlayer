import QtQuick
import "SettingsArt.js" as Art

// The linework gets the travelling light, not the entire (fixed) pointer target.
Item {
    id:icon
    required property string symbol
    required property Item control
    objectName:"settingIcon-"+symbol
    width:25;height:width
    property real progress:control.animate && (control.hovered || control.visualFocus) ? 1 : 0
    Behavior on progress { Ease {ms:control.hovered ? 245 : 185} }
    readonly property real push:control.ripple
    readonly property real angle: {
        if(symbol==="settings" || symbol==="menuSettings")return 42
        if(symbol==="history")return 26
        if(symbol==="resume")return 56
        if(symbol==="film")return -10
        if(symbol==="loop")return 20
        return 0
    }
    readonly property point offset: {
        switch(symbol){
            case "screen":return Qt.point(1.2,-.2)
            case "queue":return Qt.point(.25,-.95)
            case "about":return Qt.point(0,-1.35)
            case "keys":return Qt.point(0,1.1)
            case "loop":return Qt.point(0,0)
            case "folder":return Qt.point(0,1.05)
            case "tracks":return Qt.point(0,-1.1)
            case "player":return Qt.point(1.15,0)
            case "camera":return Qt.point(0,-.65)
            default:return Qt.point(0,0)
        }
    }
    Image {
        id:fixed
        visible:false;source:Art.url(icon.symbol,false)
        sourceSize:Qt.size(96,96);mipmap:true
    }
    Image {
        id:part
        visible:false;source:Art.url(icon.symbol,true)
        sourceSize:Qt.size(96,96);mipmap:true
    }
    ShaderEffect {
        id:mark
        anchors.fill:parent;anchors.margins:-4
        property var source:fixed
        property var second:part
        property vector2d sizePx:Qt.vector2d(icon.width,icon.height)
        property real heat:icon.progress
        property real whole:["loop","history","tracks","player"].includes(icon.symbol)?1:0
        property real wave:icon.push
        property real spin:icon.angle*Math.PI/180*icon.progress
        property vector2d shift:Qt.vector2d(icon.offset.x*icon.progress,icon.offset.y*icon.progress)
        property vector2d pivot:icon.symbol==="film"?Qt.vector2d(3/24,9/24):Qt.vector2d(.5,.5)
        fragmentShader:"qrc:/ui/icon.frag.qsb"
        transform:Scale {
            origin.x:mark.width*.5;origin.y:mark.height*.5
            xScale:1+.075*icon.progress+.07*icon.push
            yScale:1+.075*icon.progress+.095*icon.push
        }
    }
}

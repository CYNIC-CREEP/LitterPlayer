import QtQuick
import QtQuick.Window

Item {
    id: lens
    property real radius: Math.min(width,height)*.5
    property color tone: "#252737"
    property real transmission: 0
    property real ripple: 0
    property real sheen: 0
    property real magnify: .085
    readonly property var surface: lens.Window.window ? lens.Window.window.film : null
    readonly property vector4d viewport: {
        if(!surface || !transmission || surface.width<=0 || surface.height<=0)
            return Qt.vector4d(0,0,1,1)
        let node=lens
        let x=0, y=0
        while(node && node.parent) {
            x+=node.x; y+=node.y
            node=node.parent
        }
        return Qt.vector4d((x-surface.x)/surface.width,(y-surface.y)/surface.height,
                            width/surface.width,height/surface.height)
    }
    ShaderEffect {
        id: effect
        anchors.fill:parent;anchors.margins:-6
        property var source:lens.surface
        property vector2d area:Qt.vector2d(lens.width,lens.height)
        property vector4d sampleBox:lens.viewport
        property color pigment:lens.tone
        property real corner:lens.radius
        property real depth:lens.transmission
        property real pulse:lens.ripple
        property real gleam:lens.sheen
        property real margin:6
        fragmentShader:"qrc:/ui/glass.frag.qsb"
        transform: Scale {
            origin.x:effect.width/2;origin.y:effect.height/2
            xScale:1+lens.ripple*lens.magnify*.84
            yScale:1+lens.ripple*lens.magnify
        }
    }
}

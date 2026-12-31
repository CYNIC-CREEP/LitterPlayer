import QtQuick

// Shared by navigation, menu entries and full-width actions. The lens is
// painted inside a fixed hit area, even for very wide rows.
Glass {
    id:highlight
    required property Item control
    property bool selected:false
    property bool fillCard:false
    property real selection:selected?1:0
    Behavior on selection { Ease{ms:155} }
    radius:13
    objectName:"rowHighlight"
    // Refract the video at the row's own viewport, as the toolbar lens does.
    transmission:.78
    tone:"#202436"
    sheen:.72+.28*control.light
    ripple:control.ripple
    magnify:Math.min(.028,5/Math.max(width,1))
    opacity:Math.max(.98*selection,.87*control.light)
    visible:opacity>.001
    transform:Scale {
        origin.x:highlight.width/2;origin.y:highlight.height/2
        readonly property real inset:highlight.fillCard?4*(1-highlight.control.light):0
        xScale:1-2*inset/Math.max(1,highlight.width)
        yScale:1-2*inset/Math.max(1,highlight.height)
    }
    Rectangle {
        anchors.fill:parent
        radius:highlight.radius
        color:"transparent"
        border.color:highlight.control.visualFocus?"#cdffffff":"transparent"
    }
}

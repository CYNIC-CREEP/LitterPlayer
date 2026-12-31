import QtQuick
import QtQuick.Window
import QtQuick.Controls.Basic
Dew {
    id: b
    readonly property bool switching:Window.window?Window.window.switchingMode:false
    property string glyph
    property string hint
    property color ink: "white"
    property int iconSize: 20
    property bool flip: false
    property color accent: ink
    property real angle: 0
    property bool main: false
    property bool blocked: false
    onDownChanged: if(down) blocked=true
    onHoveredChanged: if (!hovered) blocked=false
    property bool lit: false
    property bool lens: false
    property bool sharedLens: false
    opacity: enabled ? 1 : 0.44
    Behavior on opacity { Ease { ms: 150 } }
    implicitWidth: 36; implicitHeight: 36
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: hint
    background: Item {
        Glass {
            anchors.fill:parent;anchors.margins:b.main?3:2
            tone:b.glyph==="close" && b.hovered ? "#992934":"#202436"
            transmission:.78
            Behavior on tone { ColorAnimation {duration:145} }
            ripple:b.ripple
            sheen:b.lit ? .95:b.light
            opacity:b.sharedLens ? (b.lit ? .92*(1-b.light) : 0) : b.lens ? .62+.38*b.light : Math.min(1,b.light*.9+b.ripple*.62)
            visible:!b.switching && opacity>.001
            Behavior on opacity {Ease{ms:125}}
        }
        Rectangle {
            anchors.fill:parent;anchors.margins:1
            radius:height/2;color:"transparent"
            border.color:b.visualFocus?"#f1f5ff":"transparent"
        }
    }
    contentItem: Item {
        transform:Scale {
            origin.x:b.width/2;origin.y:b.height/2
            xScale:1+.073*b.ripple
            yScale:1+.095*b.ripple
        }
        Glyph {
            anchors.centerIn: parent; size: b.iconSize
            name:b.main?"play":b.glyph; ink:b.ink; accent:b.accent; mirror:b.flip; rotation:b.angle
            // Keep the outline resident while the solid fill fades in.
            Glyph {
                anchors.centerIn:parent
                name:b.glyph==="pin" ? "pinned":""
                size:b.iconSize;ink:"white"
                opacity:b.glyph==="pin" && b.lit ? 1 : 0
                Behavior on opacity {enabled:b.animate;Ease{ms:150}}
            }
            opacity: !b.main || b.glyph==="play" ? 1:0
            scale: b.animate && opacity<1 ? .92+opacity*.08:1
            Behavior on opacity {enabled:b.animate;Ease{ms:125}}
            Behavior on rotation { enabled: b.animate; Ease { ms: 200 } }
        }
        Glyph {
            anchors.centerIn: parent; size:b.iconSize;ink:b.ink
            name:b.main?"pause":""
            opacity:b.main&&b.glyph==="pause"?1:0
            scale:b.animate ? .92+opacity*.08:1
            Behavior on opacity {enabled:b.animate;Ease{ms:125}}
        }
        Text {
            visible: b.text.length>0; text: b.text; anchors.centerIn: parent
            color: b.ink; font.family: "Segoe UI"; font.pixelSize: 16; font.weight: Font.DemiBold
        }
    }
    ToolTip {
        visible: !b.switching && (b.hovered || b.visualFocus) && b.hint!=="" && !b.down && !b.blocked && b.enabled && b.glyph!=="speaker" && b.glyph!=="muted"
        delay: 540; timeout: 2400
        padding: 8; horizontalPadding: 11
        contentItem: Text {text:b.hint;color:"white";font.pixelSize:15}
        background:Rectangle {radius:9;color:"#f3191a25";border.color:"#30ffffff"}
        enter:Transition{NumberAnimation{property:"opacity";from:0;to:1;duration:125}}
        exit:Transition{NumberAnimation{property:"opacity";to:0;duration:b.switching?0:100}}
    }
}

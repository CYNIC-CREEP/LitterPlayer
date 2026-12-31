import QtQuick
import QtQuick.Window

// A single moving highlight shared by the controls of a row.
Item {
    id: trail
    z:-1;width:0;height:0
    required property var buttons
    // Qt can deliver the new enter before the previous button's leave.
    // Hit-test one pointer position instead of picking the first hovered button.
    HoverHandler { id:pointer; parent:trail.parent; blocking:false }
    readonly property Item current: {
        if(pointer.hovered) {
            const p=pointer.point.position
            for (const button of buttons) {
                if(button && button.visible && button.enabled &&
                        button.contains(button.mapFromItem(trail.parent,p.x,p.y)))
                    return button
            }
        }
        return buttons.find(b => b && b.visible && b.enabled && (b.pressed || b.visualFocus)) || null
    }
    readonly property bool switching:Window.window?Window.window.switchingMode:false
    onSwitchingChanged:if(switching){
        slide.stop()
        coast.stop()
        last=null
    }
    property Item last:null
    property real centre:0
    readonly property bool tracking: current!==null || coast.running
    onCurrentChanged: {
        if(switching)return
        if (current) {
            // Window controls live in a nested Row, so local x is not a toolbar coordinate.
            const next=current.mapToItem(trail,current.width/2,current.height/2).x
            if (!last || glass.opacity<.08) {
                slide.stop()
                centre=next
            } else {
                slide.to=next
                slide.restart()
            }
            last=current
            coast.stop()
        } else coast.restart()
    }
    Ease {id:slide;target:trail;property:"centre";ms:180}
    Timer {id:coast;interval:55}
    Glass {
        id:glass;objectName:"titleHoverGlass"
        width:36;height:36
        x:trail.centre-width/2;y:(trail.parent.height-height)/2
        visible:!trail.switching && trail.last!==null && opacity>.001
        opacity:trail.tracking && trail.last ? 1:0
        Behavior on opacity {enabled:!trail.switching;Ease {ms:150}}
        transmission:.78
        tone:trail.last && trail.last.glyph==="close" ? "#992934" : "#202436"
        Behavior on tone {ColorAnimation {duration:145}}
        sheen:1
        ripple:trail.last?trail.last.ripple:0
        magnify:.10
        transform:Scale {
            origin.x:18;origin.y:18
            xScale:1+Math.min(.36,Math.abs(slide.to-trail.centre)*.009)*(slide.running?1:0)
        }
    }
}

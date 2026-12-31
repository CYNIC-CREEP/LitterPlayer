import QtQuick
import QtQuick.Controls.Basic

// Only the face moves. The target never scales or moves out from under the pointer.
AbstractButton {
    id: control
    hoverEnabled:true
    focusPolicy:Qt.TabFocus
    property bool animate:player.motion
    readonly property bool swollen: (pulseHold.running || (pressed && !visualFocus)) && animate
    property real ripple: 0
    property real light: hovered || visualFocus || down ? 1 : 0
    Behavior on light { Ease {ms:125} }
    states:State {
        name:"expanded";when:control.swollen
        PropertyChanges {target:control;ripple:1}
    }
    transitions:[
        Transition {
            to:"expanded"
            Ease {target:control;property:"ripple";ms:110}
        },
        Transition {
            from:"expanded"
            NumberAnimation {
                target:control;property:"ripple"
                duration:control.animate?240:0
                easing.type:Easing.BezierSpline
                easing.bezierCurve:[0.17,0.52,0.28,1.075,0.52,1.075, 0.68,1.075,0.8,1,1,1]
            }
        }
    ]
    Timer {id:pulseHold;interval:82}
    onPressed:if(animate&&!visualFocus)pulseHold.restart()
    HoverHandler { cursorShape:Qt.PointingHandCursor }
}

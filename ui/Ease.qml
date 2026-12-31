import QtQuick
NumberAnimation {
    property int ms: 180
    duration: player.motion ? ms : 0
    easing.type: Easing.BezierSpline
    easing.bezierCurve: [0.23, 1, 0.32, 1, 1, 1]
}

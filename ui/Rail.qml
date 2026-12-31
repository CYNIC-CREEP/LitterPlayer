import QtQuick

Item {
    id: root
    property real value
    property color tint
    property string tip
    property bool timeline: false
    property bool showTip: true
    readonly property bool dragging: area.pressed
    readonly property bool active: area.containsMouse || dragging
    readonly property real hoverValue: Math.min(1, Math.max(0,(area.x+area.mouseX)/width))
    readonly property real position: Math.min(1, Math.max(0,dragging ? hoverValue : value))
    // One continuous transition keeps the thumb and track in sync even on fast re-entry.
    property real emphasis: active ? 1 : 0
    Behavior on emphasis { Ease { ms: root.active ? 180 : 150 } }
    readonly property real thickness: 4 + 2 * emphasis
    readonly property real diameter: 4 + 8 * emphasis
    signal changed(real ratio)

    height: 28
    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 4
        radius: 2
        color: "#58ffffff"
        antialiasing: true
        transform: Scale {
            origin.y: track.height / 2
            yScale: root.thickness / track.height
        }
        // Keep the shadow outside the fill. An overlapping dark layer can
        // cancel the track entirely on a white video under the footer fade.
        Rectangle {
            anchors.fill:parent;anchors.margins:-.75
            radius:2.75;color:"transparent";antialiasing:true
            border {width:.75;pixelAligned:false;color:"#30070c17"}
        }
        Rectangle {
            radius: 2
            height: parent.height
            width: root.position * parent.width
            color: root.tint
            antialiasing: true
        }
    }
    Rectangle {
        objectName: root.timeline ? "seekThumb" : "volumeThumb"
        width: 12; height: width; radius: width / 2
        color: root.tint
        antialiasing: true
        anchors.verticalCenter: parent.verticalCenter
        x: root.position * root.width - width / 2
        scale: root.diameter / width
        Glass {anchors.fill:parent;radius:6;tone:"#dce1eb";sheen:1;opacity:root.timeline?root.emphasis:0;ripple:area.pressed?1:0;Behavior on ripple { Ease {ms:125} }}
    }
    MouseArea {
        id: area
        // Include the exposed half of the end knobs in the volume hit area.
        anchors.fill:parent
        anchors.leftMargin:root.timeline?0:-6
        anchors.rightMargin:anchors.leftMargin
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPressed: root.changed(root.hoverValue)
        onReleased: root.changed(root.hoverValue)
        onPositionChanged: if (pressed && !throttle.running) {
            root.changed(root.hoverValue)
            throttle.restart()
        }
        Timer { id: throttle; interval: 55 }
    }
    Rectangle {
        objectName:root.timeline?"seekTip":"volumeTip"
        color:"transparent"
        Glass {anchors.fill:parent;transmission:.39;radius:12}
        readonly property real centreX:root.hoverValue*root.width-width/2
        x:root.timeline?Math.max(-10,Math.min(root.width-width+10,centreX)):centreX
        y:root.timeline?-29:-38
        width: txt.implicitWidth+20; height: 28
        opacity: root.emphasis; visible: root.showTip && opacity>0
        transform: Translate { y: 3*(1-root.emphasis) }
        Text {
            id: txt; text: root.tip; anchors.centerIn: parent
            color: "white"; font.family: "Segoe UI"; font.pixelSize: 15; font.weight: Font.DemiBold
        }
    }
}

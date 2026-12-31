import QtQuick

Row {
    required property var host
    readonly property var lensButtons: [minimize, maximize, closeButton]
    visible: !host.full
    spacing: 4

    Tool {
        id: minimize
        objectName: "minimizeWindowButton"
        sharedLens: true
        glyph: "min"; iconSize: 17; hint: "最小化"
        onClicked: host.showMinimized()
    }
    Tool {
        id: maximize
        objectName: "maximizeWindowButton"
        animate:false
        sharedLens: true
        glyph: host.maximized ? "restore" : "max"; iconSize: 17
        hint: host.maximized ? "还原" : "最大化"
        onClicked: host.maximize()
    }
    Tool {
        id: closeButton
        objectName: "closeWindowButton"
        sharedLens: true
        glyph: "close"; iconSize: 18; hint: "关闭"
        onClicked: host.close()
    }
}

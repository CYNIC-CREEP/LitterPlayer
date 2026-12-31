import QtQuick
import "Artwork.js" as Artwork

Image {
    property string name
    property color ink: "white"
    property color accent: ink
    property int size: 22
    width: size
    height: size
    sourceSize: Qt.size(size*3, size*3)
    smooth: true
    mipmap: true
    source: name ? Artwork.url(name,ink,accent) : ""
}

import QtQuick
import MYTODOList

Item {
    id: tab
    property string label: ""
    property int count: 0
    property bool selected: false
    signal clicked()

    height: 34
    width: labelText.implicitWidth + 24

    HaloText {
        id: labelText
        anchors.centerIn: parent
        text: tab.count > 0 ? tab.label + " " + tab.count : tab.label
        font.family: Backend.uiFont
        font.pixelSize: 13
        font.weight: Theme.glass ? (tab.selected ? Font.DemiBold : Font.Medium) : (tab.selected ? Font.DemiBold : Font.Normal)
        color: tab.selected ? Theme.textPrimary : Theme.textSecondary
    }

    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: labelText.implicitWidth + 8
        height: 2
        radius: 1
        color: Theme.accent
        visible: tab.selected
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: tab.clicked()
    }
}

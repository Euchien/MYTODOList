import QtQuick
import MYTODOList

// 可复用的日期/时间输入行：输入框（自然语言，由 TimeParser 统一解析）+ 日历按钮。
// 截止时间与提醒时间共用本组件，交互与样式只维护一份。
Item {
    id: root
    width: parent ? parent.width : 0
    height: 34

    property alias text: input.text
    property alias input: input
    property string placeholder: ""
    signal calendarRequested()
    signal accepted()

    Rectangle {
        width: parent.width - 34
        height: 34
        radius: Theme.glass ? 10 : 4
        color: Theme.inputBg
        border.width: 1
        border.color: input.activeFocus ? Theme.accent : (Theme.glass ? Theme.divider : Theme.controlBorder)

        TextInput {
            id: input
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            verticalAlignment: TextInput.AlignVCenter
            font.family: Backend.uiFont
            font.pixelSize: 14
            font.weight: Font.Normal
            color: Theme.textPrimary
            selectionColor: Theme.accent
            selectedTextColor: Theme.accentText
            clip: true
            onAccepted: root.accepted()
        }

        HaloText {
            anchors.left: input.left
            anchors.verticalCenter: parent.verticalCenter
            visible: input.text.length === 0 && !input.activeFocus
            text: root.placeholder
            font.family: Backend.uiFont
            font.pixelSize: Theme.glass ? 14 : 13
            color: Theme.textDisabled
        }
    }

    Rectangle {
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: 28
        height: 34
        radius: Theme.glass ? 10 : 4
        color: Theme.glass ? (calMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                           : (calMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
        border.width: Theme.glass ? 0 : 1
        border.color: Theme.border

        Text {
            anchors.centerIn: parent
            text: "\uE787"
            font.family: Backend.iconFont
            font.pixelSize: 12
            color: Theme.textPrimary
        }

        MouseArea {
            id: calMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.calendarRequested()
        }
    }
}

import QtQuick
import MYTODOList

Item {
    id: root
    property int itemId: -1
    property string itemTitle: ""
    property bool itemDone: false
    property bool itemPinned: false
    property bool itemDaily: false
    property double itemDueAt: 0
    property double itemRemindAt: 0
    property bool editing: false
    property bool hovered: false
    property bool dragEnabled: true
    property double nowMs: Date.now()

    readonly property bool hasSchedule: itemDaily || itemDueAt > 0 || itemRemindAt > 0
    readonly property bool overdue: !itemDone && itemDueAt > 0 && nowMs > itemDueAt

    // 所有任务共用同一居中文字列宽，复选框纵向对齐；长标题在列内省略
    readonly property real textColWidth: Math.min(300, Math.max(40, width - 72))
    readonly property real textColX: (width - textColWidth) / 2

    signal toggleRequested()
    signal deleteRequested()
    signal renameRequested(string newTitle)
    signal editRequested()
    signal pinRequested()
    signal dragHandlePressed(real sceneX, real sceneY)
    signal dragHandleMoved(real sceneX, real sceneY)
    signal dragHandleReleased()

    height: hasSchedule ? 64 : 50

    Timer {
        interval: 30000
        repeat: true
        running: true
        onTriggered: root.nowMs = Date.now()
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.glass ? 12 : 4
        color: root.hovered ? (Theme.glass ? Theme.glassFill : Theme.rowHover) : "transparent"
    }

    HoverHandler {
        id: hoverHandler
        onHoveredChanged: root.hovered = hovered
    }

    // WinUI 风格复选框；桌面模式改为 Apple 提醒事项式圆形勾选圈
    Rectangle {
        id: checkBox
        x: root.textColX - 12 - width
        anchors.verticalCenter: parent.verticalCenter
        width: Theme.glass ? 22 : 20
        height: Theme.glass ? 22 : 20
        radius: Theme.glass ? width / 2 : 4
        color: root.itemDone ? Theme.accent : "transparent"
        border.width: root.itemDone ? 0 : (Theme.glass ? 1.6 : 1.5)
        border.color: checkMouse.containsMouse ? Theme.accent : Theme.controlBorder

        Text {
            anchors.centerIn: parent
            visible: root.itemDone
            text: "\uE73E"
            font.family: Backend.iconFont
            font.pixelSize: Theme.glass ? 13 : 12
            color: Theme.accentText
        }

        MouseArea {
            id: checkMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.toggleRequested()
        }
    }

    HaloText {
        id: titleLabel
        visible: !root.editing
        x: root.textColX
        width: root.textColWidth
        horizontalAlignment: Text.AlignHCenter
        anchors.top: root.hasSchedule ? parent.top : undefined
        anchors.topMargin: root.hasSchedule ? 16 : 0
        anchors.verticalCenter: root.hasSchedule ? undefined : parent.verticalCenter
        text: root.itemTitle
        font.family: Backend.uiFont
        font.pixelSize: Theme.glass ? 15 : 14
        font.weight: Theme.glass ? Font.Medium : Font.Normal
        font.letterSpacing: Theme.glass ? -0.1 : 0
        color: root.itemDone ? Theme.textSecondary : Theme.textPrimary
        font.strikeout: root.itemDone
        elide: Text.ElideRight
        maximumLineCount: 1
    }

    MouseArea {
        anchors.fill: titleLabel
        visible: !root.editing
        acceptedButtons: Qt.LeftButton
        onDoubleClicked: {
            if (!root.itemDaily)
                root.beginEdit();
        }
    }

    // 截止日期 / 提醒徽标
    Row {
        id: badgesRow
        visible: root.hasSchedule && !root.editing
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: titleLabel.bottom
        anchors.topMargin: 2
        spacing: 10

        HaloText {
            visible: root.itemDaily
            text: "每天"
            font.family: Backend.uiFont
            font.pixelSize: Theme.glass ? 12 : 11
            font.weight: Theme.glass ? Font.Medium : Font.Normal
            color: Theme.accent
        }

        HaloText {
            visible: root.itemDueAt > 0
            text: root.itemDueAt > 0 ? "截止 " + Backend.formatDue(root.itemDueAt) : ""
            font.family: Backend.uiFont
            font.pixelSize: Theme.glass ? 12 : 11
            color: root.overdue ? Theme.danger : Theme.textSecondary
        }

        HaloText {
            visible: root.itemRemindAt > 0
            text: root.itemRemindAt > 0 ? "提醒 " + Backend.formatReminder(root.itemRemindAt) : ""
            font.family: Backend.uiFont
            font.pixelSize: Theme.glass ? 12 : 11
            color: Theme.textSecondary
        }
    }

    // 行内改名输入框的局部底色：透明窗口下压住背景文字，保证可读
    Rectangle {
        visible: root.editing
        x: root.textColX - 6
        width: root.textColWidth + 12
        anchors.verticalCenter: parent.verticalCenter
        height: 30
        radius: Theme.glass ? 10 : 4
        color: Theme.inputBg
        border.width: 1
        border.color: Theme.accent
    }

    TextInput {
        id: editInput
        visible: root.editing
        x: root.textColX
        width: root.textColWidth
        anchors.verticalCenter: parent.verticalCenter
        height: 30
        verticalAlignment: TextInput.AlignVCenter
        font.family: Backend.uiFont
        font.pixelSize: Theme.glass ? 15 : 14
        font.weight: Font.Normal
        color: Theme.textPrimary
        selectionColor: Theme.accent
        selectedTextColor: Theme.accentText
        clip: true
        selectByMouse: true
        onAccepted: root.finishEdit()
        onActiveFocusChanged: {
            if (!activeFocus && root.editing)
                root.finishEdit()
        }
        Keys.onEscapePressed: {
            root.editing = false
        }
    }

    // 拖拽手柄（手动排序模式常显，不依赖悬停；自动排序时隐藏）
    Rectangle {
        id: dragHandle
        anchors.right: editBtn.left
        anchors.verticalCenter: parent.verticalCenter
        width: root.dragEnabled ? 20 : 0
        height: 28
        radius: Theme.glass ? 10 : 4
        visible: root.dragEnabled
        color: dragMouse.containsMouse ? Theme.pressed : "transparent"

        Text {
            anchors.centerIn: parent
            text: "\uE700"
            font.family: Backend.iconFont
            font.pixelSize: 11
            color: Theme.textSecondary
        }

        MouseArea {
            id: dragMouse
            anchors.fill: parent
            hoverEnabled: true
            preventStealing: true
            cursorShape: Qt.SizeVerCursor
            onPressed: function(mouse) {
                const p = mapToItem(null, mouse.x, mouse.y)
                root.dragHandlePressed(p.x, p.y)
            }
            onPositionChanged: function(mouse) {
                if (pressed) {
                    const p = mapToItem(null, mouse.x, mouse.y)
                    root.dragHandleMoved(p.x, p.y)
                }
            }
            onReleased: root.dragHandleReleased()
            onCanceled: root.dragHandleReleased()
        }
    }

    // 置顶按钮：悬停显示，已置顶时常显高亮
    Rectangle {
        id: pinBtn
        anchors.right: deleteBtn.left
        anchors.verticalCenter: parent.verticalCenter
        width: 28
        height: 28
        radius: Theme.glass ? 14 : 4
        color: pinMouse.containsMouse ? Theme.pressed : "transparent"
        visible: !root.itemDaily && (root.hovered || root.itemPinned || pinMouse.containsMouse)

        Text {
            anchors.centerIn: parent
            text: root.itemPinned ? "" : ""
            font.family: Backend.iconFont
            font.pixelSize: 12
            color: root.itemPinned ? Theme.accent : Theme.textSecondary
        }

        MouseArea {
            id: pinMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.pinRequested()
        }
    }

    // 编辑按钮（悬停显示）：打开截止日期/提醒设置
    Rectangle {
        id: editBtn
        anchors.right: pinBtn.left
        anchors.verticalCenter: parent.verticalCenter
        width: 28
        height: 28
        radius: Theme.glass ? 14 : 4
        color: editMouse.containsMouse ? Theme.pressed : "transparent"
        visible: !root.itemDaily && (root.hovered || editMouse.containsMouse)

        Text {
            anchors.centerIn: parent
            text: "\uE70F"
            font.family: Backend.iconFont
            font.pixelSize: 12
            color: Theme.textSecondary
        }

        MouseArea {
            id: editMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.editRequested()
        }
    }

    Rectangle {
        id: deleteBtn
        anchors.right: parent.right
        anchors.rightMargin: 2
        anchors.verticalCenter: parent.verticalCenter
        width: 28
        height: 28
        radius: Theme.glass ? 14 : 4
        color: delMouse.containsMouse ? Theme.pressed : "transparent"
        visible: !root.itemDaily && (root.hovered || delMouse.containsMouse)

        Text {
            anchors.centerIn: parent
            text: "\uE74D"
            font.family: Backend.iconFont
            font.pixelSize: 12
            color: Theme.textSecondary
        }

        MouseArea {
            id: delMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.deleteRequested()
        }
    }

    function beginEdit() {
        editInput.text = root.itemTitle
        root.editing = true
        editInput.forceActiveFocus()
        editInput.selectAll()
    }

    function finishEdit() {
        if (!root.editing)
            return
        root.editing = false
        const t = editInput.text.trim()
        if (t.length > 0 && t !== root.itemTitle)
            root.renameRequested(t)
    }
}

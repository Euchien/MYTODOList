import QtQuick
import MYTODOList

// 每日重复待办管理：列表（编辑 / 删除 / 启停）+ 新建 / 编辑表单
Item {
    id: root
    anchors.fill: parent
    visible: false
    z: 50

    property var tasks: []
    property int editingId: -1
    property string errorText: ""
    property int pendingDeleteId: -1
    property string pendingDeleteTitle: ""

    function open() {
        errorText = "";
        pendingDeleteId = -1;
        refresh();
        beginNew();
        visible = true;
    }

    function close() {
        visible = false;
    }

    function refresh() {
        tasks = Backend.dailyTasks() || [];
    }

    function beginNew() {
        editingId = -1;
        titleInput.text = "";
        errorText = "";
    }

    function beginEdit(t) {
        editingId = t.id;
        titleInput.text = t.title;
        errorText = "";
    }

    function save() {
        const t = titleInput.text.trim();
        if (t.length === 0) {
            errorText = "请输入任务标题";
            titleInput.forceActiveFocus();
            return;
        }
        let ok = false;
        if (editingId > 0)
            ok = Backend.updateDailyTaskTitle(editingId, t);
        else
            ok = Backend.addDailyTask(t) > 0;
        if (!ok) {
            errorText = "保存失败，请检查输入";
            return;
        }
        beginNew();
        refresh();
    }

    function toggleEnabled(t) {
        Backend.setDailyTaskEnabled(t.id, !t.enabled);
        refresh();
    }

    function askDelete(t) {
        pendingDeleteId = t.id;
        pendingDeleteTitle = t.title;
    }

    function doDelete() {
        if (pendingDeleteId <= 0)
            return;
        const id = pendingDeleteId;
        pendingDeleteId = -1;
        Backend.removeDailyTask(id);
        if (editingId === id)
            beginNew();
        refresh();
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.visible
        onActivated: {
            if (root.pendingDeleteId > 0)
                root.pendingDeleteId = -1;
            else
                root.close();
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.glass ? 22 : Theme.radius
        color: "#99000000"
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onClicked: root.close()
    }

    Rectangle {
        id: dialog
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 340)
        height: Math.min(parent.height - 32, 440)
        radius: Theme.glass ? 20 : 8
        color: Theme.dialogSurface
        border.width: 1
        border.color: Theme.border

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            hoverEnabled: true
        }

        Flickable {
            id: flick
            anchors.fill: parent
            anchors.margins: 14
            clip: true
            contentWidth: width
            contentHeight: formCol.height
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: formCol
                width: flick.width
                spacing: 8

                Item {
                    width: parent.width
                    height: 26

                    HaloText {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        text: "每日重复待办"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 17 : 15
                        font.weight: Font.DemiBold
                        font.letterSpacing: Theme.glass ? -0.1 : 0
                        color: Theme.textPrimary
                    }

                    Rectangle {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        width: 26
                        height: 26
                        radius: 4
                        color: closeMouse.containsMouse ? Theme.hover : "transparent"
                        Text {
                            anchors.centerIn: parent
                            text: "\uE8BB"
                            font.family: Backend.iconFont
                            font.pixelSize: 11
                            color: Theme.textPrimary
                        }
                        MouseArea {
                            id: closeMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.close()
                        }
                    }
                }

                HaloText {
                    width: parent.width
                    text: "每天出现在「今日」视图中，当天可打勾，次日自动重置；删除会同时清掉它的完成记录。"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    color: Theme.textSecondary
                    wrapMode: Text.Wrap
                }

                // 列表
                Item {
                    width: parent.width
                    height: root.tasks.length > 0 ? Math.min(184, root.tasks.length * 38) : 28

                    HaloText {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.tasks.length === 0
                        text: "还没有每日重复待办，在下方新建"
                        font.family: Backend.uiFont
                        font.pixelSize: 11
                        color: Theme.textDisabled
                    }

                    Flickable {
                        anchors.fill: parent
                        visible: root.tasks.length > 0
                        clip: true
                        contentWidth: width
                        contentHeight: taskCol.height
                        boundsBehavior: Flickable.StopAtBounds

                        Column {
                            id: taskCol
                            width: parent.width
                            spacing: 2

                            Repeater {
                                model: root.tasks

                                delegate: Rectangle {
                                    width: taskCol.width
                                    height: 36
                                    radius: Theme.glass ? 10 : 4
                                    color: modelData.id === root.editingId ? Theme.hover : "transparent"

                                    HaloText {
                                        anchors.left: parent.left
                                        anchors.right: rowSwitch.left
                                        anchors.rightMargin: 6
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: modelData.title
                                        font.family: Backend.uiFont
                                        font.pixelSize: Theme.glass ? 14 : 12
                                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                                        color: modelData.enabled ? Theme.textPrimary : Theme.textDisabled
                                        elide: Text.ElideRight
                                    }

                                    Rectangle {
                                        id: rowSwitch
                                        anchors.right: rowEdit.left
                                        anchors.rightMargin: 4
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 32
                                        height: 18
                                        radius: 9
                                        color: modelData.enabled ? Theme.accent : Theme.controlBorder

                                        Rectangle {
                                            width: 14
                                            height: 14
                                            radius: 7
                                            y: 2
                                            x: modelData.enabled ? parent.width - width - 2 : 2
                                            color: "#FFFFFF"
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.toggleEnabled(modelData)
                                        }
                                    }

                                    Rectangle {
                                        id: rowEdit
                                        anchors.right: rowDelete.left
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 24
                                        height: 24
                                        radius: Theme.glass ? 12 : 4
                                        color: editMouse.containsMouse ? Theme.pressed : "transparent"
                                        Text {
                                            anchors.centerIn: parent
                                            text: "\uE70F"
                                            font.family: Backend.iconFont
                                            font.pixelSize: 11
                                            color: Theme.textSecondary
                                        }
                                        MouseArea {
                                            id: editMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.beginEdit(modelData)
                                        }
                                    }

                                    Rectangle {
                                        id: rowDelete
                                        anchors.right: parent.right
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 24
                                        height: 24
                                        radius: Theme.glass ? 12 : 4
                                        color: delMouse.containsMouse ? Theme.pressed : "transparent"
                                        Text {
                                            anchors.centerIn: parent
                                            text: "\uE74D"
                                            font.family: Backend.iconFont
                                            font.pixelSize: 11
                                            color: Theme.textSecondary
                                        }
                                        MouseArea {
                                            id: delMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.askDelete(modelData)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: 1
                    color: Theme.divider
                }

                HaloText {
                    text: root.editingId > 0 ? "编辑每日任务" : "新建每日任务"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 14 : 12
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                HaloText {
                    text: "标题"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    color: Theme.textSecondary
                }

                Rectangle {
                    width: parent.width
                    height: 34
                    radius: Theme.glass ? 10 : 4
                    color: Theme.inputBg
                    border.width: 1
                    border.color: titleInput.activeFocus ? Theme.accent : (Theme.glass ? Theme.divider : Theme.controlBorder)

                    TextInput {
                        id: titleInput
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        verticalAlignment: TextInput.AlignVCenter
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 15 : 13
                        color: Theme.textPrimary
                        selectionColor: Theme.accent
                        selectedTextColor: Theme.accentText
                        clip: true
                        onAccepted: root.save()
                    }
                }

                HaloText {
                    width: parent.width
                    visible: text.length > 0
                    text: root.errorText
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    color: Theme.danger
                    wrapMode: Text.Wrap
                }

                Item {
                    width: parent.width
                    height: 32

                    HaloText {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.editingId > 0
                        text: "取消编辑"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 13 : 11
                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                        color: Theme.accent

                        MouseArea {
                            anchors.fill: parent
                            anchors.margins: -6
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.beginNew()
                        }
                    }

                    Rectangle {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        width: 68
                        height: 30
                        radius: Theme.glass ? 15 : 4
                        color: saveMouse.containsMouse ? Qt.lighter(Theme.accent, 1.08) : Theme.accent

                        HaloText {
                            anchors.centerIn: parent
                            text: root.editingId > 0 ? "保存" : "新建"
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 13 : 12
                            font.weight: Font.DemiBold
                            color: Theme.accentText
                        }

                        MouseArea {
                            id: saveMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.save()
                        }
                    }
                }
            }
        }
    }

    // 删除确认浮层
    Rectangle {
        anchors.fill: parent
        z: 10
        radius: Theme.glass ? 22 : Theme.radius
        visible: root.pendingDeleteId > 0
        color: "#66000000"

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            hoverEnabled: true
        }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 56, 280)
            height: 128
            radius: Theme.glass ? 20 : 8
            color: Theme.dialogSurface
            border.width: 1
            border.color: Theme.border

            Column {
                anchors.centerIn: parent
                width: parent.width - 28
                spacing: 10

                HaloText {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "删除每日重复待办？"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 17 : 13
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                HaloText {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: root.pendingDeleteTitle
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 13 : 12
                    color: Theme.textSecondary
                    elide: Text.ElideRight
                }

                HaloText {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: "完成记录也会一并删除"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 10
                    color: Theme.textDisabled
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 10

                    Rectangle {
                        width: 76
                        height: 30
                        radius: Theme.glass ? 15 : 4
                        color: Theme.glass ? (cancelDelMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                                           : (cancelDelMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
                        border.width: Theme.glass ? 0 : 1
                        border.color: Theme.controlBorder

                        HaloText {
                            anchors.centerIn: parent
                            text: "取消"
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 13 : 12
                            font.weight: Theme.glass ? Font.Medium : Font.Normal
                            color: Theme.textPrimary
                        }

                        MouseArea {
                            id: cancelDelMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.pendingDeleteId = -1
                        }
                    }

                    Rectangle {
                        width: 76
                        height: 30
                        radius: Theme.glass ? 15 : 4
                        color: doDelMouse.containsMouse ? Qt.lighter("#C42B1C", 1.1) : "#C42B1C"

                        HaloText {
                            anchors.centerIn: parent
                            text: "删除"
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 13 : 12
                            font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                            color: "#FFFFFF"
                        }

                        MouseArea {
                            id: doDelMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.doDelete()
                        }
                    }
                }
            }
        }
    }
}

import QtQuick
import MYTODOList

// 每日固定日程管理：列表（编辑 / 删除 / 启停）+ 新建 / 编辑表单
Item {
    id: root
    anchors.fill: parent
    visible: false
    z: 50

    property var routines: []
    property int editingId: -1
    property bool formRemind: false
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
        routines = Backend.routines() || [];
    }

    function beginNew() {
        editingId = -1;
        titleInput.text = "";
        startInput.text = "09:00";
        endInput.text = "10:00";
        formRemind = false;
        errorText = "";
    }

    function beginEdit(r) {
        editingId = r.id;
        titleInput.text = r.title;
        startInput.text = Backend.formatMinutes(r.startMinute);
        endInput.text = Backend.formatMinutes(r.endMinute);
        formRemind = !!r.remind;
        errorText = "";
    }

    function save() {
        const t = titleInput.text.trim();
        if (t.length === 0) {
            errorText = "请输入日程标题";
            titleInput.forceActiveFocus();
            return;
        }
        const sm = Backend.parseTimeInput(startInput.text.trim());
        if (sm < 0) {
            errorText = "开始时间格式不对：例 08:00、8点、早上8点、下午3点半";
            startInput.forceActiveFocus();
            return;
        }
        const em = Backend.parseTimeInput(endInput.text.trim());
        if (em < 0) {
            errorText = "结束时间格式不对：例 09:00、9点、24:00";
            endInput.forceActiveFocus();
            return;
        }
        if (sm >= em) {
            errorText = "结束时间要晚于开始时间";
            endInput.forceActiveFocus();
            return;
        }
        let ok = false;
        if (editingId > 0)
            ok = Backend.updateRoutine(editingId, t, sm, em, formRemind);
        else
            ok = Backend.addRoutine(t, sm, em, formRemind) > 0;
        if (!ok) {
            errorText = "保存失败，请检查输入";
            return;
        }
        beginNew();
        refresh();
    }

    function toggleEnabled(r) {
        Backend.setRoutineEnabled(r.id, !r.enabled);
        refresh();
    }

    function askDelete(r) {
        pendingDeleteId = r.id;
        pendingDeleteTitle = r.title;
    }

    function doDelete() {
        if (pendingDeleteId <= 0)
            return;
        const id = pendingDeleteId;
        pendingDeleteId = -1;
        Backend.removeRoutine(id);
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

    // 遮罩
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
        width: Math.min(parent.width - 32, 350)
        height: Math.min(parent.height - 32, 520)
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

                // 标题行
                Item {
                    width: parent.width
                    height: 26

                    HaloText {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        text: "每日固定日程"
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
                    text: "每天自动出现在日历中，不参与待办完成打勾；到点提醒可单独开启。"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    color: Theme.textSecondary
                    wrapMode: Text.Wrap
                }

                // 列表
                Item {
                    width: parent.width
                    height: root.routines.length > 0 ? Math.min(156, root.routines.length * 36) : 28

                    HaloText {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.routines.length === 0
                        text: "还没有固定日程，在下方新建"
                        font.family: Backend.uiFont
                        font.pixelSize: 11
                        color: Theme.textDisabled
                    }

                    Flickable {
                        anchors.fill: parent
                        visible: root.routines.length > 0
                        clip: true
                        contentWidth: width
                        contentHeight: routineCol.height
                        boundsBehavior: Flickable.StopAtBounds

                        Column {
                            id: routineCol
                            width: parent.width
                            spacing: 2

                            Repeater {
                                model: root.routines

                                delegate: Rectangle {
                                    width: routineCol.width
                                    height: 34
                                    radius: Theme.glass ? 10 : 4
                                    color: modelData.id === root.editingId ? Theme.hover : "transparent"

                                    HaloText {
                                        id: timeLabel
                                        anchors.left: parent.left
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 86
                                        text: Backend.formatMinutes(modelData.startMinute) + "–" + Backend.formatMinutes(modelData.endMinute)
                                        font.family: Backend.uiFont
                                        font.pixelSize: Theme.glass ? 12 : 11
                                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                                        color: modelData.enabled ? Theme.accent : Theme.textDisabled
                                        elide: Text.ElideRight
                                    }

                                    HaloText {
                                        id: titleLabel
                                        anchors.left: timeLabel.right
                                        anchors.leftMargin: 4
                                        anchors.right: bellIcon.left
                                        anchors.rightMargin: 4
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: modelData.title
                                        font.family: Backend.uiFont
                                        font.pixelSize: Theme.glass ? 14 : 12
                                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                                        color: modelData.enabled ? Theme.textPrimary : Theme.textDisabled
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        id: bellIcon
                                        anchors.right: rowSwitch.left
                                        anchors.rightMargin: 5
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: modelData.remind
                                        width: visible ? 12 : 0
                                        text: "\uE7ED"
                                        font.family: Backend.iconFont
                                        font.pixelSize: 10
                                        color: Theme.accent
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
                    text: root.editingId > 0 ? "编辑固定日程" : "新建固定日程"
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

                Row {
                    width: parent.width
                    spacing: 8

                    Column {
                        width: (parent.width - 8) / 2
                        spacing: 4

                        HaloText {
                            text: "开始时间"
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
                            border.color: startInput.activeFocus ? Theme.accent : (Theme.glass ? Theme.divider : Theme.controlBorder)

                            TextInput {
                                id: startInput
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
                    }

                    Column {
                        width: (parent.width - 8) / 2
                        spacing: 4

                        HaloText {
                            text: "结束时间"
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
                            border.color: endInput.activeFocus ? Theme.accent : (Theme.glass ? Theme.divider : Theme.controlBorder)

                            TextInput {
                                id: endInput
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
                    }
                }

                Item {
                    width: parent.width
                    height: 26

                    HaloText {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        text: "到开始时间提醒"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 14 : 12
                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                        color: Theme.textPrimary
                    }

                    Rectangle {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        width: 38
                        height: 20
                        radius: 10
                        color: root.formRemind ? Theme.accent : Theme.controlBorder

                        Rectangle {
                            width: 14
                            height: 14
                            radius: 7
                            anchors.verticalCenter: parent.verticalCenter
                            x: root.formRemind ? parent.width - width - 3 : 3
                            color: "#FFFFFF"
                            Behavior on x { NumberAnimation { duration: 120 } }
                        }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.formRemind = !root.formRemind
                        }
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
                    text: "删除固定日程？"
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

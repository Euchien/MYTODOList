import QtQuick
import MYTODOList

// 任务详情弹窗：标题 + 截止日期 + 提醒时间（均支持自然语言；右侧日历按钮选日期）
Item {
    id: root
    anchors.fill: parent
    visible: false
    z: 40

    property int editTaskId: -1
    property string calendarTarget: "due"
    property alias dueInput: dueField
    property alias remindInput: remindField
    signal accepted(string title, real dueAt, real remindAt)

    function openNew(title) {
        editTaskId = -1
        titleInput.text = title ? title : ""
        dueInput.text = ""
        remindInput.text = ""
        errorText.text = ""
        visible = true
        titleInput.forceActiveFocus()
    }

    function openEdit(task) {
        editTaskId = task.id
        titleInput.text = task.title
        dueInput.text = Backend.toDateInput(task.dueAt)
        remindInput.text = Backend.toDateTimeInput(task.remindAt)
        errorText.text = ""
        visible = true
        titleInput.forceActiveFocus()
    }

    function cancel() {
        visible = false
    }

    function openCalendar(target) {
        calendarTarget = target
        const base = target === "due" ? dueInput.text.trim() : remindInput.text.trim()
        // 复用同一套自然语言解析（相对时间/明天三点半/绝对日期）来定位日历月份
        const ms = target === "due" ? Backend.parseDateInput(base) : Backend.parseDateTimeInput(base)
        let d = new Date()
        if (ms > 0)
            d = new Date(ms)
        calendarPopup.open(d.getFullYear(), d.getMonth() + 1)
    }

    function onCalendarDateSelected(iso) {
        if (calendarTarget === "due") {
            dueInput.text = iso
        } else {
            const tm = remindInput.text.match(/(\d{1,2}:\d{2})/)
            const time = tm ? tm[1] : "09:00"
            remindInput.text = iso + " " + time
        }
    }

    function onCalendarCleared() {
        if (calendarTarget === "due")
            dueInput.text = ""
        else
            remindInput.text = ""
    }

    function trySave() {
        const t = titleInput.text.trim()
        if (t.length === 0) {
            errorText.text = "请输入任务标题"
            titleInput.forceActiveFocus()
            return
        }
        const due = Backend.parseDateInput(dueInput.text)
        if (due < 0) {
            errorText.text = "截止时间格式不对：例 明天、一分钟后、明天三点半、2026-12-20 09:30"
            dueInput.forceActiveFocus()
            return
        }
        const remind = Backend.parseDateTimeInput(remindInput.text)
        if (remind < 0) {
            errorText.text = "提醒时间格式不对：例 一分钟后、明天三点半、明天 09:00、2026-12-20 09:30"
            remindInput.forceActiveFocus()
            return
        }
        visible = false
        root.accepted(t, due, remind)
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.visible
        onActivated: {
            if (calendarPopup.visible)
                calendarPopup.visible = false
            else
                root.cancel()
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.glass ? 22 : Theme.radius
        color: "#99000000"
    }

    // 挡住弹窗后面的点击
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
    }

    Rectangle {
        id: dialog
        width: Math.min(parent.width - 48, 320)
        height: contentCol.implicitHeight + 40
        anchors.centerIn: parent
        radius: Theme.glass ? 20 : 8
        color: Theme.dialogSurface
        border.width: 1
        border.color: Theme.border

        Column {
            id: contentCol
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 18
            width: parent.width - 36
            spacing: 8

            Text {
                text: root.editTaskId > 0 ? "编辑待办" : "添加待办"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 17 : 15
                font.weight: Font.DemiBold
                font.letterSpacing: Theme.glass ? -0.1 : 0
                color: Theme.textPrimary
            }

            Text {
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
                    font.pixelSize: Theme.glass ? 15 : 14
                    color: Theme.textPrimary
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.accentText
                    clip: true
                    onAccepted: root.trySave()
                }
            }

            Text {
                text: "截止时间（留空 = 不设置）"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 12 : 11
                color: Theme.textSecondary
            }
            ScheduleField {
                id: dueField
                placeholder: "例 明天 / 一分钟后 / 明天三点半"
                onCalendarRequested: root.openCalendar("due")
                onAccepted: root.trySave()
            }

            Text {
                text: "提醒时间（留空 = 不提醒）"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 12 : 11
                color: Theme.textSecondary
            }
            ScheduleField {
                id: remindField
                placeholder: "例 一分钟后 / 明天三点半 / 明天 09:00"
                onCalendarRequested: root.openCalendar("remind")
                onAccepted: root.trySave()
            }

            Text {
                id: errorText
                width: parent.width
                visible: text.length > 0
                wrapMode: Text.Wrap
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 12 : 11
                color: Theme.danger
            }

            Item {
                width: parent.width
                height: 32

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    Rectangle {
                        width: 64
                        height: 30
                        radius: Theme.glass ? 15 : 4
                        color: Theme.glass ? (cancelMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                                           : (cancelMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
                        border.width: Theme.glass ? 0 : 1
                        border.color: Theme.controlBorder
                        Text {
                            anchors.centerIn: parent
                            text: "取消"
                            font.family: Backend.uiFont
                            font.pixelSize: 13
                            font.weight: Theme.glass ? Font.Medium : Font.Normal
                            color: Theme.textPrimary
                        }
                        MouseArea {
                            id: cancelMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.cancel()
                        }
                    }

                    Rectangle {
                        width: 64
                        height: 30
                        radius: Theme.glass ? 15 : 4
                        color: saveMouse.containsMouse ? Qt.lighter(Theme.accent, 1.1) : Theme.accent
                        Text {
                            anchors.centerIn: parent
                            text: "保存"
                            font.family: Backend.uiFont
                            font.pixelSize: 13
                            font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                            color: Theme.accentText
                        }
                        MouseArea {
                            id: saveMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.trySave()
                        }
                    }
                }
            }
        }
    }

    // 月历弹窗（在详情弹窗之上）
    CalendarPopup {
        id: calendarPopup
        onDateSelected: (iso) => root.onCalendarDateSelected(iso)
        onCleared: root.onCalendarCleared()
    }
}

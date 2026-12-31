import QtQuick
import MYTODOList

// 今日任务模式：只显示今天要做的事
// 分组：已逾期（未完成） → 今天到期（含已完成） → 每日重复待办（按当天完成状态）
Item {
    id: root

    signal manageDailyTasksRequested()
    signal taskEditRequested(int taskId)

    property string todayKey: ""
    property string todayLabel: ""
    property var overdueTasks: []
    property var todayTasks: []
    property var dailyList: []
    readonly property bool hasAny: overdueTasks.length > 0 || todayTasks.length > 0 || dailyList.length > 0

    function pad2(n) {
        return n < 10 ? "0" + n : "" + n;
    }

    function localKey(d) {
        return d.getFullYear() + "-" + pad2(d.getMonth() + 1) + "-" + pad2(d.getDate());
    }

    function refresh() {
        const now = new Date();
        const y = now.getFullYear();
        const m = now.getMonth();
        const d = now.getDate();
        const start = new Date(y, m, d, 0, 0, 0, 0).getTime();
        const end = new Date(y, m, d + 1, 0, 0, 0, 0).getTime();
        root.todayKey = localKey(now);
        root.todayLabel = (m + 1) + "月" + d + "日 " + ["周日", "周一", "周二", "周三", "周四", "周五", "周六"][now.getDay()];

        const all = Backend.tasks() || [];
        const od = [];
        const td = [];
        for (let i = 0; i < all.length; ++i) {
            const t = all[i];
            const due = Number(t.dueAt || 0);
            if (due <= 0)
                continue;
            if (due >= start && due < end) {
                td.push(t);
            } else if (due < start && !t.done) {
                od.push(t);
            }
        }
        od.sort(function(a, b) { return Number(a.dueAt) - Number(b.dueAt); });
        td.sort(function(a, b) { return Number(a.dueAt) - Number(b.dueAt); });
        root.overdueTasks = od;
        root.todayTasks = td;

        const ds = Backend.dailyTasks() || [];
        const dl = [];
        for (let i = 0; i < ds.length; ++i) {
            if (ds[i].enabled)
                dl.push(ds[i]);
        }
        root.dailyList = dl;
    }

    function checkRollover() {
        const now = new Date();
        if (localKey(now) !== root.todayKey)
            refresh();
    }

    Component.onCompleted: refresh()
    onVisibleChanged: {
        if (visible)
            refresh();
    }

    Timer {
        interval: 60000
        repeat: true
        running: true
        onTriggered: root.checkRollover()
    }

    // 中心文案：无任务时作为空状态主文案完整居中；有任务时作为淡色背景层
    HaloText {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 300)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: "知止而后有定，定而后能静，静而后能安，安而后能虑，虑而后能得"
        font.family: Backend.uiFont
        font.pixelSize: Theme.glass ? 16 : 15
        font.weight: (Theme.glass && !root.hasAny) ? Font.Medium : Font.Normal
        lineHeight: Theme.glass ? 1.6 : 1.5
        color: Theme.textSecondary
        opacity: root.hasAny ? (Theme.glass ? 0.10 : 0.14) : 1.0
        z: 0
    }

    // 顶部：今天日期 + 管理每日任务
    Item {
        id: header
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 30
        z: 1

        HaloText {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            text: root.todayLabel
            font.family: Backend.uiFont
            font.pixelSize: Theme.glass ? 17 : 13
            font.weight: Font.DemiBold
            font.letterSpacing: Theme.glass ? -0.2 : 0
            color: Theme.textPrimary
        }

        Rectangle {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: manageText.implicitWidth + 12
            height: Theme.glass ? 26 : 24
            radius: Theme.glass ? 13 : 4
            color: manageMouse.containsMouse ? Theme.hover : "transparent"

            HaloText {
                id: manageText
                anchors.centerIn: parent
                text: "管理每日任务"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 13 : 11
                font.weight: Theme.glass ? Font.Medium : Font.Normal
                color: Theme.accent
            }

            MouseArea {
                id: manageMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.manageDailyTasksRequested()
            }
        }
    }

    Flickable {
        id: flick
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: 4
        clip: true
        contentWidth: width
        contentHeight: contentCol.height
        boundsBehavior: Flickable.StopAtBounds
        z: 1

        Column {
            id: contentCol
            width: flick.width
            spacing: 2

            // ---- 已逾期（只显示未完成）----
            Item {
                width: parent.width
                height: visible ? 26 : 0
                visible: root.overdueTasks.length > 0

                HaloText {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 4
                    text: "已逾期 · " + root.overdueTasks.length
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                    font.letterSpacing: Theme.glass ? 0.3 : 0
                    color: Theme.danger
                }
            }

            Repeater {
                model: root.overdueTasks

                delegate: TaskRow {
                    width: contentCol.width
                    itemId: modelData.id
                    itemTitle: modelData.title
                    itemDone: false
                    itemPinned: !!modelData.pinned
                    itemDueAt: Number(modelData.dueAt || 0)
                    itemRemindAt: Number(modelData.remindAt || 0)
                    dragEnabled: false
                    onToggleRequested: Backend.setTaskDone(modelData.id, true)
                    onRenameRequested: function(newTitle) {
                        Backend.updateTaskTitle(modelData.id, newTitle);
                    }
                    onDeleteRequested: Backend.removeTask(modelData.id)
                    onPinRequested: Backend.setTaskPinned(modelData.id, !modelData.pinned)
                    onEditRequested: root.taskEditRequested(modelData.id)
                }
            }

            // ---- 今天到期（含已完成）----
            Item {
                width: parent.width
                height: visible ? 26 : 0
                visible: root.todayTasks.length > 0

                HaloText {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 4
                    text: "今天到期 · " + root.todayTasks.length
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                    font.letterSpacing: Theme.glass ? 0.3 : 0
                    color: Theme.textSecondary
                }
            }

            Repeater {
                model: root.todayTasks

                delegate: TaskRow {
                    width: contentCol.width
                    itemId: modelData.id
                    itemTitle: modelData.title
                    itemDone: !!modelData.done
                    itemPinned: !!modelData.pinned
                    itemDueAt: Number(modelData.dueAt || 0)
                    itemRemindAt: Number(modelData.remindAt || 0)
                    dragEnabled: false
                    onToggleRequested: Backend.setTaskDone(modelData.id, !modelData.done)
                    onRenameRequested: function(newTitle) {
                        Backend.updateTaskTitle(modelData.id, newTitle);
                    }
                    onDeleteRequested: Backend.removeTask(modelData.id)
                    onPinRequested: Backend.setTaskPinned(modelData.id, !modelData.pinned)
                    onEditRequested: root.taskEditRequested(modelData.id)
                }
            }

            // ---- 每日重复（启用中；当天状态）----
            Item {
                width: parent.width
                height: visible ? 26 : 0
                visible: root.dailyList.length > 0

                HaloText {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 4
                    text: "每日重复 · " + root.dailyList.length
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                    font.letterSpacing: Theme.glass ? 0.3 : 0
                    color: Theme.accent
                }
            }

            Repeater {
                model: root.dailyList

                delegate: TaskRow {
                    width: contentCol.width
                    itemId: modelData.id
                    itemTitle: modelData.title
                    itemDone: !!modelData.doneToday
                    itemDaily: true
                    dragEnabled: false
                    onToggleRequested: Backend.setDailyTaskDone(modelData.id, !modelData.doneToday)
                }
            }
        }
    }
}

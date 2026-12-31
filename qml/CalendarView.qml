import QtQuick
import MYTODOList

// 日历视图：月视图（周一为首列，6×7）+ 当日安排（待办 + 每日固定日程）
Item {
    id: root

    signal manageRoutinesRequested()
    signal taskEditRequested(int taskId)

    property int calYear: 2026
    property int calMonth: 1
    property string selectedKey: ""
    property string todayKey: ""
    property string selectedLabel: ""
    property var days: []
    property var rangeTasks: []
    property var allRoutines: []
    property var selectedTasks: []
    property var selectedRoutines: []
    readonly property real cellH: height < 430 ? 32 : 38

    function pad2(n) {
        return n < 10 ? "0" + n : "" + n;
    }

    function keyOf(y, m, d) {
        return y + "-" + pad2(m) + "-" + pad2(d);
    }

    function keyFromMs(ms) {
        const d = new Date(ms);
        return keyOf(d.getFullYear(), d.getMonth() + 1, d.getDate());
    }

    function parseKey(key) {
        const p = String(key).split("-");
        if (p.length !== 3)
            return null;
        const y = Number(p[0]), m = Number(p[1]), d = Number(p[2]);
        if (!y || !m || !d)
            return null;
        return { y: y, m: m, d: d };
    }

    function updateSelected() {
        const p = parseKey(root.selectedKey);
        if (!p) {
            root.selectedLabel = "";
            root.selectedTasks = [];
            root.selectedRoutines = [];
            return;
        }
        const date = new Date(p.y, p.m - 1, p.d);
        root.selectedLabel = p.m + "月" + p.d + "日 " + ["周日", "周一", "周二", "周三", "周四", "周五", "周六"][date.getDay()];

        const ts = [];
        for (let i = 0; i < root.rangeTasks.length; ++i) {
            const t = root.rangeTasks[i];
            if (keyFromMs(Number(t.dueAt || 0)) === root.selectedKey)
                ts.push(t);
        }
        ts.sort(function(a, b) { return Number(a.dueAt) - Number(b.dueAt); });
        root.selectedTasks = ts;

        const rs = [];
        for (let i = 0; i < root.allRoutines.length; ++i) {
            if (root.allRoutines[i].enabled)
                rs.push(root.allRoutines[i]);
        }
        rs.sort(function(a, b) { return Number(a.startMinute) - Number(b.startMinute); });
        root.selectedRoutines = rs;
    }

    function rebuild() {
        const y = root.calYear;
        const m = root.calMonth;
        const first = new Date(y, m - 1, 1);
        const offset = (first.getDay() + 6) % 7; // 周一 = 0
        const start = new Date(y, m - 1, 1 - offset, 0, 0, 0, 0);
        const end = new Date(y, m - 1, 1 - offset + 42, 0, 0, 0, 0);

        root.rangeTasks = Backend.tasksBetween(start.getTime(), end.getTime()) || [];
        root.allRoutines = Backend.routines() || [];

        const counts = {};
        for (let i = 0; i < root.rangeTasks.length; ++i) {
            const k = keyFromMs(Number(root.rangeTasks[i].dueAt || 0));
            counts[k] = (counts[k] || 0) + 1;
        }
        let enabledRoutines = 0;
        for (let i = 0; i < root.allRoutines.length; ++i) {
            if (root.allRoutines[i].enabled)
                ++enabledRoutines;
        }

        const arr = [];
        for (let i = 0; i < 42; ++i) {
            const d = new Date(start.getFullYear(), start.getMonth(), start.getDate() + i);
            const key = keyOf(d.getFullYear(), d.getMonth() + 1, d.getDate());
            arr.push({
                day: d.getDate(),
                inMonth: (d.getFullYear() === y && d.getMonth() === m - 1),
                dateKey: key,
                isToday: key === root.todayKey,
                isSelected: key === root.selectedKey,
                taskCount: counts[key] || 0,
                routineCount: enabledRoutines
            });
        }
        root.days = arr;
        root.updateSelected();
    }

    function refresh() {
        const now = new Date();
        root.todayKey = keyOf(now.getFullYear(), now.getMonth() + 1, now.getDate());
        if (!root.selectedKey)
            root.selectedKey = root.todayKey;
        root.rebuild();
    }

    function goToday() {
        const now = new Date();
        root.todayKey = keyOf(now.getFullYear(), now.getMonth() + 1, now.getDate());
        root.calYear = now.getFullYear();
        root.calMonth = now.getMonth() + 1;
        root.selectedKey = root.todayKey;
        root.rebuild();
    }

    function goMonth(delta) {
        let y = root.calYear;
        let m = root.calMonth + delta;
        if (m < 1) {
            m = 12;
            y -= 1;
        } else if (m > 12) {
            m = 1;
            y += 1;
        }
        root.calYear = y;
        root.calMonth = m;
        if (root.todayKey.length >= 7 && root.todayKey.substring(0, 7) === y + "-" + pad2(m))
            root.selectedKey = root.todayKey;
        else
            root.selectedKey = y + "-" + pad2(m) + "-01";
        root.rebuild();
    }

    function selectDay(item) {
        root.selectedKey = item.dateKey;
        if (!item.inMonth) {
            const p = parseKey(item.dateKey);
            if (p) {
                root.calYear = p.y;
                root.calMonth = p.m;
            }
        }
        root.rebuild();
    }

    Component.onCompleted: {
        const now = new Date();
        root.calYear = now.getFullYear();
        root.calMonth = now.getMonth() + 1;
        root.todayKey = keyOf(now.getFullYear(), now.getMonth() + 1, now.getDate());
        root.selectedKey = root.todayKey;
        root.refresh();
    }

    onVisibleChanged: {
        if (visible)
            refresh();
    }

    // ---- 顶部工具条：‹ 月份 › 今天 …… 固定日程 ----
    Item {
        id: navBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 28

        Rectangle {
            id: prevBtn
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: 26
            height: 26
            radius: Theme.glass ? 13 : 4
            color: prevMouse.containsMouse ? Theme.hover : "transparent"

            Text {
                anchors.centerIn: parent
                text: "\uE76B"
                font.family: Backend.iconFont
                font.pixelSize: 11
                color: Theme.textPrimary
            }

            MouseArea {
                id: prevMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.goMonth(-1)
            }
        }

        HaloText {
            id: monthLabel
            anchors.left: prevBtn.right
            anchors.leftMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            text: root.calYear + "年" + root.calMonth + "月"
            font.family: Backend.uiFont
            font.pixelSize: Theme.glass ? 16 : 13
            font.weight: Font.DemiBold
            font.letterSpacing: Theme.glass ? -0.2 : 0
            color: Theme.textPrimary
        }

        Rectangle {
            id: nextBtn
            anchors.left: monthLabel.right
            anchors.leftMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            width: 26
            height: 26
            radius: Theme.glass ? 13 : 4
            color: nextMouse.containsMouse ? Theme.hover : "transparent"

            Text {
                anchors.centerIn: parent
                text: "\uE76C"
                font.family: Backend.iconFont
                font.pixelSize: 11
                color: Theme.textPrimary
            }

            MouseArea {
                id: nextMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.goMonth(1)
            }
        }

        Rectangle {
            id: todayBtn
            anchors.left: nextBtn.right
            anchors.leftMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            width: 36
            height: 24
            radius: Theme.glass ? 12 : 4
            color: Theme.glass ? (todayMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                               : (todayMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
            border.width: Theme.glass ? 0 : 1
            border.color: Theme.border

            HaloText {
                anchors.centerIn: parent
                text: "今天"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 13 : 11
                font.weight: Theme.glass ? Font.Medium : Font.Normal
                color: Theme.accent
            }

            MouseArea {
                id: todayMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.goToday()
            }
        }

        Rectangle {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: routinesText.implicitWidth + 12
            height: 24
            radius: Theme.glass ? 12 : 4
            color: routinesMouse.containsMouse ? Theme.hover : "transparent"

            HaloText {
                id: routinesText
                anchors.centerIn: parent
                text: "固定日程"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 13 : 11
                font.weight: Theme.glass ? Font.Medium : Font.Normal
                color: Theme.accent
            }

            MouseArea {
                id: routinesMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.manageRoutinesRequested()
            }
        }
    }

    // ---- 星期表头 ----
    Row {
        id: weekHeader
        anchors.top: navBar.bottom
        anchors.topMargin: 4
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width
        height: 18

        Repeater {
            model: ["一", "二", "三", "四", "五", "六", "日"]

            delegate: HaloText {
                width: weekHeader.width / 7
                horizontalAlignment: Text.AlignHCenter
                text: modelData
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 11 : 10
                font.weight: Theme.glass ? Font.Medium : Font.Normal
                color: Theme.textSecondary
            }
        }
    }

    // ---- 6×7 日期格 ----
    Grid {
        id: grid
        anchors.top: weekHeader.bottom
        anchors.topMargin: 2
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width
        height: root.cellH * 6
        columns: 7

        Repeater {
            model: root.days

            delegate: Rectangle {
                width: grid.width / 7
                height: root.cellH
                radius: Theme.glass ? 10 : 5
                color: modelData.isSelected
                       ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, Theme.dark ? 0.30 : 0.16)
                       : (cellMouse.containsMouse ? Theme.hover : "transparent")
                border.width: (modelData.isToday && !modelData.isSelected) ? 1 : 0
                border.color: Theme.accent

                HaloText {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 2
                    text: modelData.day
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    font.weight: (modelData.isToday || modelData.isSelected) ? Font.DemiBold : (Theme.glass ? Font.Medium : Font.Normal)
                    color: !modelData.inMonth
                           ? Theme.textDisabled
                           : (modelData.isSelected ? Theme.accent : (modelData.isToday ? Theme.accent : Theme.textPrimary))
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 3
                    spacing: 2

                    Repeater {
                        model: Math.min(modelData.taskCount, 3)

                        delegate: Rectangle {
                            width: 4
                            height: 4
                            radius: 2
                            color: Theme.accent
                        }
                    }

                    Rectangle {
                        visible: modelData.routineCount > 0
                        width: 4
                        height: 4
                        radius: 2
                        color: Theme.textSecondary
                    }
                }

                MouseArea {
                    id: cellMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.selectDay(modelData)
                }
            }
        }
    }

    // ---- 当日安排 ----
    Item {
        id: dayPanel
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: grid.bottom
        anchors.topMargin: 6
        anchors.bottom: parent.bottom

        HaloText {
            id: selectedTitle
            anchors.left: parent.left
            anchors.top: parent.top
            text: root.selectedLabel
            font.family: Backend.uiFont
            font.pixelSize: Theme.glass ? 15 : 12
            font.weight: Font.DemiBold
            font.letterSpacing: Theme.glass ? -0.1 : 0
            color: Theme.textPrimary
        }

        Flickable {
            id: dayFlick
            anchors.top: selectedTitle.bottom
            anchors.topMargin: 4
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            clip: true
            contentWidth: width
            contentHeight: dayCol.height
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: dayCol
                width: dayFlick.width
                spacing: 2

                HaloText {
                    width: parent.width
                    height: visible ? 34 : 0
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    visible: root.selectedTasks.length === 0 && root.selectedRoutines.length === 0
                    text: "这一天没有安排"
                    font.family: Backend.uiFont
                    font.pixelSize: 12
                    color: Theme.textDisabled
                }

                // 当天到期的待办
                Repeater {
                    model: root.selectedTasks

                    delegate: Item {
                        width: dayCol.width
                        height: 32

                        HaloText {
                            anchors.left: parent.left
                            anchors.right: timeLabel.left
                            anchors.rightMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.title
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 13 : 12
                            font.weight: Theme.glass ? Font.Medium : Font.Normal
                            color: modelData.done ? Theme.textDisabled : Theme.textPrimary
                            font.strikeout: !!modelData.done
                            elide: Text.ElideRight
                        }

                        HaloText {
                            id: timeLabel
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: Backend.formatDue(modelData.dueAt)
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 12 : 11
                            color: Theme.textSecondary
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.taskEditRequested(modelData.id)
                        }
                    }
                }

                // 当天的每日固定日程
                Repeater {
                    model: root.selectedRoutines

                    delegate: Item {
                        width: dayCol.width
                        height: 32

                        HaloText {
                            anchors.left: parent.left
                            anchors.right: routineTime.left
                            anchors.rightMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: (modelData.enabled ? "" : "（已停用）") + modelData.title + (modelData.remind ? "  · 提醒" : "")
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 13 : 12
                            font.weight: Theme.glass ? Font.Medium : Font.Normal
                            color: Theme.textPrimary
                            elide: Text.ElideRight
                        }

                        HaloText {
                            id: routineTime
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: Backend.formatMinutes(modelData.startMinute) + "–" + Backend.formatMinutes(modelData.endMinute)
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 12 : 11
                            color: Theme.accent
                        }
                    }
                }
            }
        }
    }
}

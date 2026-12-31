import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Effects
import QtQml
import MYTODOList

Window {
    id: win
    width: 368
    height: 580
    minimumWidth: 300
    minimumHeight: 380
    visible: false
    title: "待办事项"
    color: "transparent"
    // z-order 与毛玻璃由 Backend 用 Win32 管（pinMode: 0 普通 / 1 置顶 / 2 贴桌面）
    flags: Qt.FramelessWindowHint | Qt.Tool

    // 首次启动默认停靠屏幕右上角（只在初始化时读一次，不绑定 x/y，避免缩放时位置被重置）
    readonly property real initialX: Screen.desktopAvailableWidth - width - 48
    readonly property real initialY: 72
    // 字体/控件统一缩放：取窗口宽高相对设计基准（368×580）的较小比例，保证整页仍放得下；夹在 0.9–2.2
    readonly property real uiScale: Math.max(0.9, Math.min(2.2, Math.min(win.width / 368, win.height / 580)))

    property string filter: "all"      // all | active | done
    readonly property string viewMode: Backend.viewMode
    property var allTasks: []
    property var reminderQueue: []
    property var activeReminder: null
    property int dragTaskId: -1
    property int dragIndex: -1

    readonly property int activeCount: {
        let n = 0;
        for (let i = 0; i < allTasks.length; ++i)
            if (!allTasks[i].done)
                ++n;
        return n;
    }
    readonly property int doneCount: allTasks.length - activeCount
    // 当前筛选下可见的置顶任务数：为 0 时隐藏置顶栏
    readonly property int pinnedVisibleCount: {
        let n = 0;
        for (let i = 0; i < allTasks.length; ++i) {
            const t = allTasks[i];
            if (!t.pinned)
                continue;
            if (filter === "all" || (filter === "active" && !t.done) || (filter === "done" && t.done))
                ++n;
        }
        return n;
    }

    Binding {
        target: Theme
        property: "dark"
        value: Backend.darkMode
    }
    Binding {
        target: Theme
        property: "glass"
        value: Backend.glass
    }
    Binding {
        target: Theme
        property: "uiScale"
        value: win.uiScale
    }

    Connections {
        target: Backend
        function onReminderTriggered(id, title, dueAt, remindAt) {
            win.enqueueReminder(id, title, dueAt);
        }
        function onRoutineReminderTriggered(id, title, startMinute) {
            win.enqueueRoutineReminder(id, title, startMinute);
        }
        function onTasksChanged() {
            win.reload();
        }
        function onRoutinesChanged() {
            win.reload();
        }
        function onDailyTasksChanged() {
            win.reload();
        }
        function onViewModeChanged() {
            win.reload();
        }
    }

    onClosing: function (close) {
        close.accepted = Backend.handleCloseRequest(win);
    }

    function reload() {
        allTasks = Backend.tasks();
        updateFilter();
        todayView.refresh();
        calendarView.refresh();
    }

    function updateFilter() {
        filteredModel.clear();
        for (let i = 0; i < allTasks.length; ++i) {
            const t = allTasks[i];
            if (filter === "all" || (filter === "active" && !t.done) || (filter === "done" && t.done)) {
                filteredModel.append({
                    taskId: t.id,
                    taskTitle: t.title,
                    done: t.done,
                    dueAt: t.dueAt || 0,
                    remindAt: t.remindAt || 0,
                    pinned: !!t.pinned
                });
            }
        }
    }

    function addTaskFromInput() {
        const t = taskInput.text.trim();
        if (t.length === 0)
            return;
        Backend.addTask(t);
        taskInput.text = "";
        reload();
        taskInput.forceActiveFocus();
    }

    function openEditor(taskId) {
        for (let i = 0; i < allTasks.length; ++i) {
            if (allTasks[i].id === taskId) {
                taskEditor.openEdit(allTasks[i]);
                return;
            }
        }
    }

    function enqueueReminder(id, title, dueAt) {
        reminderQueue.push({
            kind: "task",
            id: id,
            title: title,
            dueAt: dueAt
        });
        reminderQueue = reminderQueue;
        if (activeReminder === null)
            showNextReminder();
    }

    function enqueueRoutineReminder(id, title, startMinute) {
        reminderQueue.push({
            kind: "routine",
            id: id,
            title: title,
            startMinute: startMinute
        });
        reminderQueue = reminderQueue;
        if (activeReminder === null)
            showNextReminder();
    }

    function showNextReminder() {
        if (reminderQueue.length === 0) {
            activeReminder = null;
            // 提醒全部处理完，恢复原来的 z-order（置顶/贴桌面/普通）
            Backend.setPinMode(Backend.pinMode);
            return;
        }
        activeReminder = reminderQueue.shift();
        reminderQueue = reminderQueue;
        Backend.bringToFront(win);
    }

    function dismissReminder() {
        activeReminder = null;
        showNextReminder();
    }

    function startDrag(taskId, sceneX, sceneY) {
        // 置顶组与普通组各自判断是否处于手动排序，互不影响
        let pinned = false;
        for (let k = 0; k < allTasks.length; ++k) {
            if (allTasks[k].id === taskId) {
                pinned = !!allTasks[k].pinned;
                break;
            }
        }
        const mode = pinned ? Backend.pinnedSortMode : Backend.sortMode;
        if (mode !== "manual")
            return;
        for (let i = 0; i < filteredModel.count; ++i) {
            if (filteredModel.get(i).taskId === taskId) {
                win.dragTaskId = taskId;
                win.dragIndex = i;
                return;
            }
        }
    }

    function moveDrag(sceneX, sceneY) {
        if (win.dragTaskId < 0)
            return;
        const p = listView.mapFromItem(null, sceneX, sceneY);
        const idx = listView.indexAt(p.x, p.y);
        if (idx < 0 || idx >= filteredModel.count || idx === win.dragIndex)
            return;
        // 只能在同一分组内拖动（置顶/普通 × 未完成/已完成）；列表按组连续排列
        const dragged = filteredModel.get(win.dragIndex);
        const target = filteredModel.get(idx);
        if (!!dragged.pinned !== !!target.pinned || !!dragged.done !== !!target.done)
            return;
        filteredModel.move(win.dragIndex, idx, 1);
        win.dragIndex = idx;
    }

    function finishDrag() {
        if (win.dragTaskId < 0)
            return;
        win.dragTaskId = -1;
        // 过滤视图（全部/未完成/已完成）都能拖：只重排当前可见项，隐藏项保持原位
        const visibleIds = [];
        const visibleSet = {};
        for (let i = 0; i < filteredModel.count; ++i) {
            const id = filteredModel.get(i).taskId;
            visibleIds.push(id);
            visibleSet[id] = true;
        }
        const merged = [];
        let k = 0;
        for (let i = 0; i < win.allTasks.length; ++i) {
            const id = win.allTasks[i].id;
            merged.push(visibleSet[id] ? visibleIds[k++] : id);
        }
        // 只写 sort_order，不改任何一组的排序模式
        Backend.reorderTasks(merged);
    }

    function emptyHint() {
        if (filter === "active")
            return "没有未完成的任务";
        if (filter === "done")
            return "还没有已完成的任务";
        return "暂无待办，写一条吧";
    }

    // 供外部（--open-settings 测试/扩展）打开设置
    function openSettings() {
        settingsDialog.open();
    }

    Component.onCompleted: {
        win.x = initialX;
        win.y = initialY;
        Backend.attachWindow(win);   // 有保存的几何则覆盖初始位置
        reload();
        win.visible = true;
        Backend.setPinMode(Backend.pinMode);   // 窗口显示后再应用一次 z-order / 毛玻璃
        taskInput.forceActiveFocus();
    }

    // ---- 缩放容器：窗口变化时整体字号/控件等比缩放，视觉尺寸始终铺满窗口 ----
    Item {
        id: scaledRoot
        width: win.width / Theme.uiScale
        height: win.height / Theme.uiScale
        scale: Theme.uiScale
        transformOrigin: Item.TopLeft
        // 水平居中内容列：设计基准最大宽度 520（随 uiScale 等比放大）；窄窗口自动铺满（左右各留 14）
        readonly property real contentWidth: Math.min(width - 28, 520)

        // ---- 窗口阴影与卡片（桌面毛玻璃模式：无外 margin、无自绘阴影，靠 DWM 圆角+Acrylic）----
        RectangularShadow {
            anchors.fill: card
            radius: card.radius
            blur: 14
            spread: 1
            offset: Qt.vector2d(0, 3)
            color: Theme.shadow
            visible: !Theme.glass
        }

        Rectangle {
            id: card
            anchors.fill: parent
            anchors.margins: Theme.glass ? 0 : 8
            // 桌面模式借鉴 Apple 大圆角卡片 + 柔和纵向材质渐变（不再用 DWM 的小圆角裁剪）
            radius: Theme.glass ? 22 : Theme.radius
            color: Theme.surface
            border.width: 1
            border.color: Theme.border

            // 材质渐变只铺在桌面模式（向内收 1px，让外圈高光边框显示在填充之上）；普通模式仍是纯色 Fluent 卡片
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1
                radius: parent.radius - 1
                visible: Theme.glass
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Theme.surfaceTop }
                    GradientStop { position: 1.0; color: Theme.surfaceBottom }
                }
            }
        }

        // ---- 标题栏 ----
        Item {
            id: titleBar
            anchors.left: card.left
            anchors.right: card.right
            anchors.top: card.top
            anchors.leftMargin: 1
            anchors.rightMargin: 1
            anchors.topMargin: 1
            height: 44

            MouseArea {
                id: titleDrag
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                enabled: !Backend.locked
                onPressed: Backend.startMove(win)
            }

            Rectangle {
                id: appIcon
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                width: 20
                height: 20
                radius: 5
                color: Theme.accent
                Text {
                    anchors.centerIn: parent
                    text: "\uE73E"
                    font.family: Backend.iconFont
                    font.pixelSize: 11
                    color: Theme.accentText
                }
            }

            HaloText {
                anchors.left: appIcon.right
                anchors.leftMargin: 9
                anchors.verticalCenter: parent.verticalCenter
                text: "待办事项"
                font.family: Backend.uiFont
                // 桌面模式：Apple 式大标题（16pt / Semibold / 轻微收紧字距）
                font.pixelSize: Theme.glass ? 16 : 13
                font.weight: Font.DemiBold
                font.letterSpacing: Theme.glass ? -0.2 : 0
                color: Theme.textPrimary
            }

            Row {
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                // 置顶（HWND_TOPMOST）
                Rectangle {
                    width: 40
                    height: 28
                    radius: Theme.glass ? 10 : 4
                    color: Backend.pinMode === 1 ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, Theme.dark ? 0.22 : 0.14) : (pinMouse.containsMouse ? Theme.hover : "transparent")
                    ToolTip.visible: pinMouse.containsMouse
                    ToolTip.text: "置顶：保持在所有窗口之上"

                    HaloText {
                        anchors.centerIn: parent
                        text: "置顶"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 12 : 11
                        font.weight: Theme.glass ? (Backend.pinMode === 1 ? Font.DemiBold : Font.Medium) : (Backend.pinMode === 1 ? Font.DemiBold : Font.Normal)
                        color: Backend.pinMode === 1 ? Theme.accent : Theme.textSecondary
                    }

                    MouseArea {
                        id: pinMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Backend.setPinMode(Backend.pinMode === 1 ? 0 : 1)
                    }
                }

                // 贴桌面（HWND_BOTTOM + 毛玻璃）
                Rectangle {
                    width: 40
                    height: 28
                    radius: Theme.glass ? 10 : 4
                    color: Backend.pinMode === 2 ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, Theme.dark ? 0.22 : 0.14) : (desktopMouse.containsMouse ? Theme.hover : "transparent")
                    ToolTip.visible: desktopMouse.containsMouse
                    ToolTip.text: "贴在桌面：始终位于普通窗口下方（毛玻璃）"

                    HaloText {
                        anchors.centerIn: parent
                        text: "桌面"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 12 : 11
                        font.weight: Theme.glass ? (Backend.pinMode === 2 ? Font.DemiBold : Font.Medium) : (Backend.pinMode === 2 ? Font.DemiBold : Font.Normal)
                        color: Backend.pinMode === 2 ? Theme.accent : Theme.textSecondary
                    }

                    MouseArea {
                        id: desktopMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Backend.setPinMode(Backend.pinMode === 2 ? 0 : 2)
                    }
                }

                // 固定（锁定窗口位置：禁用标题栏拖动与边角缩放）
                Rectangle {
                    width: 40
                    height: 28
                    radius: Theme.glass ? 10 : 4
                    color: Backend.locked ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, Theme.dark ? 0.22 : 0.14) : (lockMouse.containsMouse ? Theme.hover : "transparent")
                    ToolTip.visible: lockMouse.containsMouse
                    ToolTip.text: Backend.locked ? "已固定：窗口不能被鼠标移动/缩放" : "固定窗口位置（禁止鼠标拖动/缩放）"

                    HaloText {
                        anchors.centerIn: parent
                        text: "固定"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 12 : 11
                        font.weight: Theme.glass ? (Backend.locked ? Font.DemiBold : Font.Medium) : (Backend.locked ? Font.DemiBold : Font.Normal)
                        color: Backend.locked ? Theme.accent : Theme.textSecondary
                    }

                    MouseArea {
                        id: lockMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Backend.setLocked(!Backend.locked)
                    }
                }

                // 设置
                Rectangle {
                    width: 28
                    height: 28
                    radius: Theme.glass ? 14 : 4
                    color: settingsMouse.containsMouse ? Theme.hover : "transparent"
                    ToolTip.visible: settingsMouse.containsMouse
                    ToolTip.text: "设置"

                    Text {
                        anchors.centerIn: parent
                        text: "\uE713"
                        font.family: Backend.iconFont
                        font.pixelSize: 12
                        color: Theme.textPrimary
                    }

                    MouseArea {
                        id: settingsMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: settingsDialog.open()
                    }
                }

                // 关闭（隐藏到托盘）
                Rectangle {
                    width: 32
                    height: 32
                    radius: Theme.glass ? 16 : 4
                    color: closeMouse.containsMouse ? "#C42B1C" : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: "\uE8BB"
                        font.family: Backend.iconFont
                        font.pixelSize: 11
                        color: closeMouse.containsMouse ? "#FFFFFF" : Theme.textPrimary
                    }

                    MouseArea {
                        id: closeMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Backend.handleCloseRequest(win)
                    }
                }
            }
        }

        // ---- 视图切换：待办 / 今日 / 日历（样式与筛选 Tab 一致的下划线）----
        Item {
            id: viewSwitch
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: titleBar.bottom
            anchors.topMargin: 2
            width: scaledRoot.contentWidth
            height: 30

            // 桌面模式：Apple 分段控件（胶囊轨道 + 白色选中浮片）；普通模式仍是下划线 Tab
            Rectangle {
                anchors.fill: viewTabs
                radius: height / 2
                color: Theme.glassFill
                visible: Theme.glass
            }

            Row {
                id: viewTabs
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                height: 30
                spacing: Theme.glass ? 0 : 8

                Repeater {
                    model: [
                        { "key": "tasks", "label": "待办" },
                        { "key": "today", "label": "今日" },
                        { "key": "calendar", "label": "日历" }
                    ]

                    delegate: Item {
                        width: 64
                        height: 30
                        readonly property bool current: win.viewMode === modelData.key

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 2
                            radius: height / 2
                            color: Theme.glassSegment
                            visible: Theme.glass && current
                        }

                        HaloText {
                            id: viewLabel
                            anchors.centerIn: parent
                            text: modelData.label
                            font.family: Backend.uiFont
                            font.pixelSize: 13
                            font.weight: Theme.glass ? (current ? Font.DemiBold : Font.Medium) : (current ? Font.DemiBold : Font.Normal)
                            color: current ? Theme.textPrimary : Theme.textSecondary
                        }

                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: viewLabel.implicitWidth + 8
                            height: 2
                            radius: 1
                            color: Theme.accent
                            visible: current && !Theme.glass
                        }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (Backend.viewMode !== modelData.key) {
                                    Backend.setViewMode(modelData.key);
                                    win.reload();
                                }
                            }
                        }
                    }
                }
            }
        }

        // ---- 输入区（随内容列水平居中）----
        Item {
            id: inputRow
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: viewSwitch.bottom
            anchors.topMargin: 4
            visible: win.viewMode === "tasks"
            width: scaledRoot.contentWidth
            height: 36

            // ---- 输入框 ----
            Rectangle {
                id: inputBox
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.top: parent.top
                height: 36
                radius: Theme.glass ? 12 : 4
                color: Theme.inputBg
                border.width: 1
                border.color: taskInput.activeFocus ? Theme.accent
                                                    : (Theme.glass ? (Theme.dark ? "#33FFFFFF" : "#26000000") : Theme.controlBorder)

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 1
                    height: 2
                    radius: 1
                    color: Theme.accent
                    visible: taskInput.activeFocus && !Theme.glass
                }

                TextInput {
                    id: taskInput
                    anchors.fill: parent
                    anchors.leftMargin: Theme.glass ? 13 : 10
                    anchors.rightMargin: Theme.glass ? 13 : 10
                    verticalAlignment: TextInput.AlignVCenter
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 15 : 14
                    font.weight: Font.Normal
                    color: Theme.textPrimary
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.accentText
                    clip: true
                    onAccepted: win.addTaskFromInput()
                    Keys.onEscapePressed: {
                        taskInput.text = "";
                        taskInput.focus = false;
                    }

                    HaloText {
                        anchors.left: taskInput.left
                        anchors.verticalCenter: parent.verticalCenter
                        visible: taskInput.text.length === 0 && !taskInput.activeFocus
                        //A lots Things to do , A Lots People to love.
                        text: "有很多值得做的事，有很多值得爱的人"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 15 : 14
                        color: Theme.textDisabled
                    }
                }
            }
        }

        //添加任务
        Rectangle {
            id: addBtn
            anchors.right: detailBtn.left
            anchors.rightMargin: 4
            anchors.top: detailBtn.top
            width: 36
            height: 36
            radius: Theme.glass ? 18 : 4
            // 桌面模式：圆形系统蓝主按钮（Apple 的强调色按钮）；普通模式沿用 Fluent 方形按钮
            color: Theme.glass
                   ? (addMouse.pressed ? Qt.darker(Theme.accent, 1.08) : (addMouse.containsMouse ? Qt.lighter(Theme.accent, 1.08) : Theme.accent))
                   : (addMouse.pressed ? Theme.pressed : (addMouse.containsMouse ? Theme.hover : Theme.surfaceAlt))
            border.width: Theme.glass ? 0 : 1
            border.color: Theme.border
            ToolTip.visible: addMouse.containsMouse
            ToolTip.text: "直接添加（回车）"

            Text {
                anchors.centerIn: parent
                text: "\uE710"
                font.family: Backend.iconFont
                font.pixelSize: 14
                color: Theme.glass ? Theme.accentText : Theme.textPrimary
            }

            MouseArea {
                id: addMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: win.addTaskFromInput()
            }
        }

        // 带截止日期/提醒添加
        Rectangle {
            id: detailBtn
            anchors.right: card.right
            anchors.top: titleBar.bottom
            anchors.rightMargin: 6
            width: 36
            height: 36
            radius: Theme.glass ? 18 : 4
            color: detailMouse.pressed ? Theme.pressed : (detailMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
            border.width: Theme.glass ? 0 : 1
            border.color: Theme.border
            ToolTip.visible: detailMouse.containsMouse
            ToolTip.text: "添加带截止日期和提醒的任务"

            Text {
                anchors.centerIn: parent
                text: "\uE787"
                font.family: Backend.iconFont
                font.pixelSize: 14
                color: Theme.textPrimary
            }

            MouseArea {
                id: detailMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: taskEditor.openNew(taskInput.text.trim())
            }
        }

        // ---- 筛选 Tab + 清除已完成 ----
        Item {
            id: filterRow
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: inputRow.bottom
            anchors.topMargin: 10
            visible: win.viewMode === "tasks"
            width: scaledRoot.contentWidth
            height: 34

            Row {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                spacing: 4

                FilterTab {
                    label: "全部"
                    count: win.allTasks.length
                    selected: win.filter === "all"
                    onClicked: {
                        win.filter = "all";
                        win.updateFilter();
                    }
                }
                FilterTab {
                    label: "待完成"
                    count: win.activeCount
                    selected: win.filter === "active"
                    onClicked: {
                        win.filter = "active";
                        win.updateFilter();
                    }
                }
                FilterTab {
                    label: "已完成"
                    count: win.doneCount
                    selected: win.filter === "done"
                    onClicked: {
                        win.filter = "done";
                        win.updateFilter();
                    }
                }
            }

            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: clearText.implicitWidth + 16
                height: 26
                radius: Theme.glass ? 13 : 4
                visible: win.doneCount > 0
                color: clearMouse.containsMouse ? Theme.hover : "transparent"

                HaloText {
                    id: clearText
                    anchors.centerIn: parent
                    text: "清除已完成"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 13 : 12
                    font.weight: Theme.glass ? Font.Medium : Font.Normal
                    color: Theme.accent
                }

                MouseArea {
                    id: clearMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        Backend.clearCompleted();
                        win.reload();
                    }
                }
            }
        }

        // ---- 置顶栏：当前筛选有置顶任务时显示，独立控制置顶组排序 ----
        Item {
            id: pinnedBar
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: filterRow.bottom
            anchors.topMargin: 6
            width: scaledRoot.contentWidth
            height: visible ? 22 : 0
            visible: win.viewMode === "tasks" && win.pinnedVisibleCount > 0

            HaloText {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: "置顶 " + win.pinnedVisibleCount
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 12 : 11
                font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                font.letterSpacing: Theme.glass ? 0.3 : 0
                color: Theme.textSecondary
            }

            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: pinnedSortText.implicitWidth + 12
                height: 20
                radius: Theme.glass ? 10 : 4
                color: pinnedSortMouse.containsMouse ? Theme.hover : "transparent"

                HaloText {
                    id: pinnedSortText
                    anchors.centerIn: parent
                    text: Backend.pinnedSortMode === "manual" ? "置顶排序：手动" : "置顶排序：截止日期"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    font.weight: Theme.glass ? Font.Medium : Font.Normal
                    color: Theme.accent
                }

                MouseArea {
                    id: pinnedSortMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (Backend.pinnedSortMode === "auto") {
                            const ids = [];
                            for (let i = 0; i < win.allTasks.length; ++i)
                                ids.push(win.allTasks[i].id);
                            Backend.setPinnedManualOrder(ids);
                        } else {
                            Backend.setPinnedSortMode("auto");
                        }
                        win.reload();
                    }
                }
            }
        }

        // ---- 待办列表（水平居中内容列，顶部起排：首条待办最先看到；高度随窗口自适应）----
        ListView {
            id: listView
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: pinnedBar.bottom
            anchors.bottom: footer.top
            anchors.topMargin: 6
            anchors.bottomMargin: 4
            visible: win.viewMode === "tasks"
            width: scaledRoot.contentWidth
            clip: true
            spacing: 2
            boundsBehavior: Flickable.StopAtBounds

            model: ListModel {
                id: filteredModel
            }

            ScrollBar.vertical: ScrollBar {
                id: vbar
                policy: ScrollBar.AsNeeded
                width: 6
                contentItem: Rectangle {
                    implicitWidth: 4
                    implicitHeight: 40
                    radius: 2
                    color: Theme.controlBorder
                    opacity: vbar.size < 1.0 ? 0.6 : 0.0
                }
                background: Item {}
            }

            delegate: TaskRow {
                width: listView.width
                itemId: taskId
                itemTitle: taskTitle
                itemDone: done
                itemPinned: !!pinned
                itemDueAt: dueAt
                itemRemindAt: remindAt
                dragEnabled: itemPinned ? Backend.pinnedSortMode === "manual" : Backend.sortMode === "manual"
                onToggleRequested: {
                    Backend.setTaskDone(itemId, !itemDone);
                    win.reload();
                }
                onDeleteRequested: {
                    Backend.removeTask(itemId);
                    win.reload();
                }
                onRenameRequested: newTitle => {
                    Backend.updateTaskTitle(itemId, newTitle);
                    win.reload();
                }
                onPinRequested: {
                    Backend.setTaskPinned(itemId, !itemPinned);
                    win.reload();
                }
                onEditRequested: win.openEditor(itemId)
                onDragHandlePressed: (sx, sy) => win.startDrag(itemId, sx, sy)
                onDragHandleMoved: (sx, sy) => win.moveDrag(sx, sy)
                onDragHandleReleased: win.finishDrag()
            }
        }

        // ---- 空状态 ----
        Column {
            anchors.centerIn: listView
            spacing: 10
            visible: win.viewMode === "tasks" && filteredModel.count === 0

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 44
                height: 44
                radius: 22
                color: Theme.surfaceAlt
                border.width: 1
                border.color: Theme.border
                Text {
                    anchors.centerIn: parent
                    text: "\uE73E"
                    font.family: Backend.iconFont
                    font.pixelSize: 18
                    color: Theme.textDisabled
                }
            }

            HaloText {
                anchors.horizontalCenter: parent.horizontalCenter
                text: win.emptyHint()
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 15 : 13
                color: Theme.textSecondary
            }
        }

        // ---- 底栏统计 + 排序模式 ----
        Item {
            id: footer
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: card.bottom
            anchors.bottomMargin: 8
            visible: win.viewMode === "tasks"
            width: scaledRoot.contentWidth
            height: 20

            HaloText {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: win.activeCount + " 项未完成" + (win.doneCount > 0 ? " · " + win.doneCount + " 项已完成" : "")
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 12 : 11
                color: Theme.textSecondary
            }

            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: sortText.implicitWidth + 12
                height: 20
                radius: Theme.glass ? 10 : 4
                color: sortMouse.containsMouse ? Theme.hover : "transparent"

                HaloText {
                    id: sortText
                    anchors.centerIn: parent
                    text: Backend.sortMode === "manual" ? "排序：手动" : "排序：截止日期"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 12 : 11
                    font.weight: Theme.glass ? Font.Medium : Font.Normal
                    color: Theme.accent
                }

                MouseArea {
                    id: sortMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (Backend.sortMode === "auto") {
                            const ids = [];
                            for (let i = 0; i < win.allTasks.length; ++i)
                                ids.push(win.allTasks[i].id);
                            Backend.setManualOrder(ids);
                        } else {
                            Backend.setSortMode("auto");
                        }
                        win.reload();
                    }
                }
            }
        }

        // ---- 任务详情弹窗（标题/截止日期/提醒时间 + 日历）----
        TaskEditor {
            id: taskEditor
            onAccepted: (title, dueAt, remindAt) => {
                if (taskEditor.editTaskId > 0) {
                    Backend.updateTaskTitle(taskEditor.editTaskId, title);
                    Backend.updateTaskSchedule(taskEditor.editTaskId, dueAt, remindAt);
                } else {
                    Backend.addTaskWithSchedule(title, dueAt, remindAt);
                    taskInput.text = "";
                }
                win.reload();
            }
        }

        // ---- 设置弹窗 ----
        SettingsDialog {
            id: settingsDialog
            z: 50
        }

        // ---- 今日任务视图 ----
        TodayView {
            id: todayView
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: viewSwitch.bottom
            anchors.topMargin: 6
            anchors.bottom: card.bottom
            anchors.bottomMargin: 8
            width: scaledRoot.contentWidth
            visible: win.viewMode === "today"
            onManageDailyTasksRequested: dailyTaskDialog.open()
            onTaskEditRequested: function(taskId) {
                win.openEditor(taskId);
            }
        }

        // ---- 日历视图 ----
        CalendarView {
            id: calendarView
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: viewSwitch.bottom
            anchors.topMargin: 6
            anchors.bottom: card.bottom
            anchors.bottomMargin: 8
            width: scaledRoot.contentWidth
            visible: win.viewMode === "calendar"
            onManageRoutinesRequested: routineDialog.open()
            onTaskEditRequested: function(taskId) {
                win.openEditor(taskId);
            }
        }

        // ---- 每日固定日程管理 ----
        DailyRoutineDialog {
            id: routineDialog
            z: 50
        }

        // ---- 每日重复待办管理 ----
        DailyTaskDialog {
            id: dailyTaskDialog
            z: 50
        }

        // ---- 到点提醒卡片 ----
        Item {
            id: reminderOverlay
            anchors.fill: parent
            z: 60
            visible: win.activeReminder !== null

            Rectangle {
                anchors.fill: parent
                radius: Theme.glass ? 22 : Theme.radius
                color: "#99000000"
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                hoverEnabled: true
            }

            Rectangle {
                id: reminderCard
                width: Math.min(parent.width - 48, 320)
                height: reminderCol.implicitHeight + 36
                anchors.centerIn: parent
                radius: Theme.glass ? 20 : 8
                color: Theme.dialogSurface
                border.width: 1
                border.color: Theme.border

                Column {
                    id: reminderCol
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 18
                    width: parent.width - 36
                    spacing: 8

                    HaloText {
                        text: win.activeReminder && win.activeReminder.kind === "routine" ? "每日固定日程" : "提醒"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 12 : 13
                        font.weight: Font.DemiBold
                        font.letterSpacing: Theme.glass ? 0.5 : 0
                        color: Theme.accent
                    }

                    HaloText {
                        width: parent.width
                        text: win.activeReminder ? win.activeReminder.title : ""
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 17 : 15
                        font.weight: Font.DemiBold
                        font.letterSpacing: Theme.glass ? -0.1 : 0
                        color: Theme.textPrimary
                        wrapMode: Text.Wrap
                    }

                    HaloText {
                        width: parent.width
                        visible: win.activeReminder && win.activeReminder.kind !== "routine" && win.activeReminder.dueAt > 0
                        text: visible ? "截止 " + Backend.formatDue(win.activeReminder.dueAt) : ""
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 13 : 12
                        color: Theme.textSecondary
                    }

                    HaloText {
                        width: parent.width
                        visible: win.activeReminder && win.activeReminder.kind === "routine"
                        text: visible ? "每天 " + Backend.formatMinutes(win.activeReminder.startMinute) + " 开始" : ""
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 13 : 12
                        color: Theme.textSecondary
                    }

                    Item {
                        width: parent.width
                        height: 34

                        Row {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 8

                            Rectangle {
                                visible: win.activeReminder && win.activeReminder.kind !== "routine"
                                width: 88
                                height: 30
                                radius: Theme.glass ? 15 : 4
                                color: Theme.glass
                                       ? (snoozeMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                                       : (snoozeMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
                                border.width: Theme.glass ? 0 : 1
                                border.color: Theme.controlBorder
                                HaloText {
                                    anchors.centerIn: parent
                                    text: "稍后 5 分钟"
                                    font.family: Backend.uiFont
                                    font.pixelSize: Theme.glass ? 13 : 12
                                    font.weight: Theme.glass ? Font.Medium : Font.Normal
                                    color: Theme.textPrimary
                                }
                                MouseArea {
                                    id: snoozeMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        Backend.snoozeReminder(win.activeReminder.id, 5);
                                        win.dismissReminder();
                                    }
                                }
                            }

                            Rectangle {
                                visible: win.activeReminder && win.activeReminder.kind !== "routine"
                                width: 56
                                height: 30
                                radius: Theme.glass ? 15 : 4
                                color: doneMouse.containsMouse ? Qt.lighter(Theme.accent, 1.1) : Theme.accent
                                HaloText {
                                    anchors.centerIn: parent
                                    text: "完成"
                                    font.family: Backend.uiFont
                                    font.pixelSize: Theme.glass ? 13 : 12
                                    font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                                    color: Theme.accentText
                                }
                                MouseArea {
                                    id: doneMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        Backend.setTaskDone(win.activeReminder.id, true);
                                        win.reload();
                                        win.dismissReminder();
                                    }
                                }
                            }

                            Rectangle {
                                visible: win.activeReminder && win.activeReminder.kind !== "routine"
                                width: 56
                                height: 30
                                radius: Theme.glass ? 15 : 4
                                color: closeReminderMouse.containsMouse ? Theme.hover : "transparent"
                                HaloText {
                                    anchors.centerIn: parent
                                    text: "关闭"
                                    font.family: Backend.uiFont
                                    font.pixelSize: Theme.glass ? 13 : 12
                                    font.weight: Theme.glass ? Font.Medium : Font.Normal
                                    color: Theme.textSecondary
                                }
                                MouseArea {
                                    id: closeReminderMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: win.dismissReminder()
                                }
                            }

                            Rectangle {
                                visible: win.activeReminder && win.activeReminder.kind === "routine"
                                width: 72
                                height: 30
                                radius: Theme.glass ? 15 : 4
                                color: ackMouse.containsMouse ? Qt.lighter(Theme.accent, 1.1) : Theme.accent

                                HaloText {
                                    anchors.centerIn: parent
                                    text: "知道了"
                                    font.family: Backend.uiFont
                                    font.pixelSize: Theme.glass ? 13 : 12
                                    font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                                    color: Theme.accentText
                                }

                                MouseArea {
                                    id: ackMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: win.dismissReminder()
                                }
                            }
                        }
                    }
                }
            }
        }

        // ---- 窗口边缘缩放热区（锁定后禁用）----
        MouseArea {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 6
            enabled: !Backend.locked
            cursorShape: Qt.SizeHorCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.LeftEdge)
        }
        MouseArea {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 6
            enabled: !Backend.locked
            cursorShape: Qt.SizeHorCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.RightEdge)
        }
        MouseArea {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 6
            enabled: !Backend.locked
            cursorShape: Qt.SizeVerCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.TopEdge)
        }
        MouseArea {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: 6
            enabled: !Backend.locked
            cursorShape: Qt.SizeVerCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.BottomEdge)
        }
        MouseArea {
            anchors.left: parent.left
            anchors.top: parent.top
            width: 10
            height: 10
            enabled: !Backend.locked
            cursorShape: Qt.SizeFDiagCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.LeftEdge | Qt.TopEdge)
        }
        MouseArea {
            anchors.right: parent.right
            anchors.top: parent.top
            width: 10
            height: 10
            enabled: !Backend.locked
            cursorShape: Qt.SizeBDiagCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.RightEdge | Qt.TopEdge)
        }
        MouseArea {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            width: 10
            height: 10
            enabled: !Backend.locked
            cursorShape: Qt.SizeBDiagCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.LeftEdge | Qt.BottomEdge)
        }
        MouseArea {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            width: 10
            height: 10
            enabled: !Backend.locked
            cursorShape: Qt.SizeFDiagCursor
            acceptedButtons: Qt.LeftButton
            onPressed: Backend.startResize(win, Qt.RightEdge | Qt.BottomEdge)
        }
    }
}

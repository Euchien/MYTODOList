# 扩展与自定义指南

## 方式一：改主题（QML）

`qml/Theme.qml` 是唯一的配色 / 材质入口（普通模式 Fluent 配色；`glass` 桌面模式为 Apple 风 token）：

```qml
readonly property color accent: dark ? (glass ? "#64D2FF" : "#60CDFF") : (glass ? "#0066D6" : "#005FB8")
readonly property color surfaceTop: glass ? (dark ? "#D92C2C2E" : "#D9FFFFFF") : ...
readonly property color glassFill: dark ? "#3D767680" : "#1F767680"
```

- `dark` 由系统深浅色绑定；`glass` 由桌面模式（pinMode==2）绑定。
- 字体/控件随窗口缩放：改 `Main.qml` 的 `uiScale` 公式；所有界面随 `scaledRoot` 整体等比缩放，像素值按设计基准写即可。
- 字体族：统一写 `font.family: Backend.uiFont`。`AppController::uiFont()` 会按窗口形态切换：普通 / 置顶用系统 `Segoe UI Variable Text`；桌面模式优先用 **v0.2.0 随 exe 内置的 Noto Sans SC 可变字体**（`assets/fonts/NotoSansSC-VF.ttf`，SIL OFL 1.1，由 `qt_add_resources(appfonts ...)` 编译进资源并在构造时 `QFontDatabase::addApplicationFont(":/assets/fonts/NotoSansSC-VF.ttf")` 注册），资源异常时才回退 SF Pro Text/Display → PingFang SC → MiSans → HarmonyOS Sans SC → Microsoft YaHei UI。以启动日志 `bundled font: ... families= QList("Noto Sans SC", ...)` 与 `ui fonts: ... | desktop: "Noto Sans SC"` 为准。不要写死 `Noto Sans SC` 以外的系统字体名；也不要把内置字体文件移出 `assets/fonts/`（`CMakeLists.txt` 与 `AppController` 的路径是成对契约）。
- 桌面模式文字可读性：`qml/HaloText.qml` 是统一文字基类但已**不再描边或强制加粗**；可读性来自 `Theme.surfaceTop → surfaceBottom` 的奶白 / 烟黑半透明渐变材质，以及按语义设定的字号 / 字重（大标题 16–17 DemiBold、正文 15 Medium、次要信息 12–13 Regular、分组标题 12 DemiBold）。新增文字用 `HaloText` 并显式写 `font.pixelSize` 与 `font.weight`，`Theme.glass` 分支只用来做尺寸 / 字重的微调，不要再用 `Theme.glass ? Font.Bold` 一刀切。
- 桌面模式常用形状 token：卡片圆角 `Theme.glass ? 22 : Theme.radius`、弹窗 `Theme.glass ? 20 : 8`；半透明填充 `Theme.glassFill / Theme.glassFillHover`（分段轨道、次按钮）；分段选中浮片 `Theme.glassSegment`；分隔线 `Theme.divider`。
- 不要改 C++ 的 QML 调用名（`Backend.xxx`），这是稳定契约。

## 方式二：改配置（settings.ini）

| 键 | 取值 | 说明 |
| --- | --- | --- |
| `window/geometry` | QRect | 上次窗口位置尺寸 |
| `window/pinMode` | 0/1/2 | 0 普通、1 置顶、2 贴桌面（透明） |
| `window/locked` | true/false | 固定（禁止鼠标移动/缩放） |
| `ui/sortMode` | auto/manual | 普通任务：auto=按截止日期，manual=手动拖拽顺序 |
| `ui/pinnedSortMode` | auto/manual | 置顶任务：auto=按截止日期，manual=置顶组手动拖拽顺序（与 `ui/sortMode` 互不影响） |
| `ui/viewMode` | tasks/today/calendar | 上次所在视图：待办 / 今日 / 日历（默认 tasks） |
| `ui/theme` | system/light/dark | 外观模式 |

## 方式三：C++ / 插件回调

### 门面信号（QML 或外部 C++ 都可连接）

```cpp
connect(&controller, &AppController::taskAdded, [](const TodoTask &t) { /* ... */ });
connect(&controller, &AppController::reminderTriggered, ...);
connect(&controller, &AppController::routineReminderTriggered, ...);
```

信号：`taskAdded(TodoTask)`、`taskUpdated(TodoTask)`、`taskCompleted(TodoTask)`、`taskRemoved(int)`、`reminderTriggered(id,title,dueAt,remindAt)`、`routineReminderTriggered(id,title,startMinute)`、`tasksChanged()`、`viewModeChanged()`、`routinesChanged()`、`dailyTasksChanged()`、`pinModeChanged()`、`lockedChanged()`、`glassChanged()`、`sortModeChanged()`、`pinnedSortModeChanged()`。`TodoTask` 含 `pinned` 字段。

### 写一个插件

1. 参考 `examples/extension-example/`：
   - 继承 `QObject` 和 `TodoExtension`，加 `Q_OBJECT`、`Q_INTERFACES(TodoExtension)`、`Q_PLUGIN_METADATA(IID MYTODO_EXTENSION_IID FILE "exampleplugin.json")`。
   - 覆盖 `name()` 与需要的钩子：`onTaskAdded`、`onTaskUpdated`、`onTaskCompleted`、`onTaskRemoved`、`onReminderDue`、`onPinModeChanged`、`onLockedChanged`。
2. 用同一套 Qt 工具链编译成 `.dll`（CMake 的 `MODULE` 库），需要包含 `src/` 目录。
3. 把生成的 `TodoExamplePlugin.dll` 放到 **exe 同目录的 `plugins/`** 下（例如 `build/Desktop_Qt_6_12_1_MSVC2022_64bit_Release/plugins/`）。
4. 启动后看 `todo.log` 里的 `plugin loaded: ExamplePlugin 1.0 ...` 与 `[ExamplePlugin]` 日志。

`TodoExtension` 接口的 IID 带版本号：`org.euchien.MYTODOList.TodoExtension/1.0`。

### 门面 API 清单（QML 用 `Backend.<name>`）

- 任务：`tasks()`、`tasksBetween(fromMs,toMs)`（截止时间在 [fromMs,toMs) 内的任务，按 due_at、id 升序，供日历使用）、`addTask(title)`、`addTaskWithSchedule(title,dueAt,remindAt)`、`setTaskDone(id,done)`、`setTaskPinned(id,pinned)`、`updateTaskTitle(id,title)`、`updateTaskSchedule(id,dueAt,remindAt)`、`removeTask(id)`、`clearCompleted()`、`reorderTasks(ids)`、`setManualOrder(ids)`、`setSortMode("auto"|"manual")`、`setPinnedManualOrder(ids)`、`setPinnedSortMode("auto"|"manual")`。`tasks()` 返回顺序：置顶组在前，组内未完成在前；置顶组按 `pinnedSortMode`、普通组按 `sortMode` 排序。
- 视图：属性 `viewMode`（`tasks` / `today` / `calendar`）、`setViewMode(mode)`（写 `ui/viewMode` 并持久化）。
- 每日固定日程（新增）：`routines()`、`addRoutine(title,startMinute,endMinute,remind)`、`updateRoutine(id,title,startMinute,endMinute,remind)`、`setRoutineEnabled(id,enabled)`、`removeRoutine(id)`。`startMinute` 取 0..1439；`endMinute` 取 1..1440（1440 表示 24:00），必须 start < end。
- 每日重复待办（新增）：`dailyTasks()`（返回全部每日任务，含 `enabled` 与当天的 `doneToday`）、`addDailyTask(title)`、`updateDailyTaskTitle(id,title)`、`setDailyTaskEnabled(id,enabled)`、`removeDailyTask(id)`（同时删除它的完成记录）、`setDailyTaskDone(id,done)`（只写/删当天的完成记录，次日自动重置）。
- 时间：`parseDateInput(text)`、`parseDateTimeInput(text)`（两者共用 `TimeParser` 同一套自然语言识别：只写日期时截止取当天结束、提醒取 09:00；写明时刻/相对时间时按该时刻）、`parseTimeInput(text)`（解析成 0..1440 分钟：支持 `08:00`、`8点`、`早上8点`、`下午3点半`、`24:00` 等；失败 -1）、`formatMinutes(minutes)`、`formatDue(ms)`、`formatReminder(ms)`、`toDateInput(ms)`、`toDateTimeInput(ms)`、`snoozeReminder(id,minutes)`
- 窗口：`attachWindow(win)`、`startMove(win)`、`startResize(win,edges)`、`setPinMode(mode)`、`setLocked(bool)`、`bringToFront(win)`、`showWindow()`、`toggleWindow()`、`handleCloseRequest(win)`、`quitApp()`
- 属性：`darkMode`、`themeMode`、`autostartEnabled`、`appVersion`、`uiFont`、`iconFont`、`pinMode`、`locked`、`glass`、`sortMode`、`pinnedSortMode`、`viewMode`、`trayAvailable`
- 设置：`setThemeMode("system"|"light"|"dark")`、`setAutostartEnabled(bool)`、`refreshAutostart()`

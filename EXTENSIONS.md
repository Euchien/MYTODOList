# 扩展与自定义指南

## 方式一：改主题（QML）

`qml/Theme.qml` 是唯一的配色入口：

```qml
readonly property color accent: dark ? "#60CDFF" : "#005FB8"
readonly property color surface: glass ? ... : ...
```

- `dark` 由系统深浅色绑定；`glass` 由桌面模式（pinMode==2）绑定。
- 字体/控件随窗口缩放：改 `Main.qml` 的 `uiScale` 公式；所有界面随 `scaledRoot` 整体等比缩放，像素值按设计基准写即可。
- 桌面透明模式文字可读性：`qml/HaloText.qml`（`Theme.glass` 下的 `Text.Outline` + `Theme.textHalo`）用于主窗口文字；新增文字组件也用它即可自动获得描边。
- 不要改 C++ 的 QML 调用名（`Backend.xxx`），这是稳定契约。

## 方式二：改配置（settings.ini）

| 键 | 取值 | 说明 |
| --- | --- | --- |
| `window/geometry` | QRect | 上次窗口位置尺寸 |
| `window/pinMode` | 0/1/2 | 0 普通、1 置顶、2 贴桌面（毛玻璃） |
| `window/locked` | true/false | 固定（禁止鼠标移动/缩放） |
| `ui/sortMode` | auto/manual | 普通任务：auto=按截止日期，manual=手动拖拽顺序 |
| `ui/pinnedSortMode` | auto/manual | 置顶任务：auto=按截止日期，manual=置顶组手动拖拽顺序（与 `ui/sortMode` 互不影响） |

## 方式三：C++ / 插件回调

### 门面信号（QML 或外部 C++ 都可连接）

```cpp
connect(&controller, &AppController::taskAdded, [](const TodoTask &t) { /* ... */ });
connect(&controller, &AppController::reminderTriggered, ...);
```

信号：`taskAdded(TodoTask)`、`taskUpdated(TodoTask)`、`taskCompleted(TodoTask)`、`taskRemoved(int)`、`reminderTriggered(id,title,dueAt,remindAt)`、`tasksChanged()`、`pinModeChanged()`、`lockedChanged()`、`glassChanged()`、`sortModeChanged()`、`pinnedSortModeChanged()`。`TodoTask` 含 `pinned` 字段。

### 写一个插件

1. 参考 `examples/extension-example/`：
   - 继承 `QObject` 和 `TodoExtension`，加 `Q_OBJECT`、`Q_INTERFACES(TodoExtension)`、`Q_PLUGIN_METADATA(IID MYTODO_EXTENSION_IID FILE "exampleplugin.json")`。
   - 覆盖 `name()` 与需要的钩子：`onTaskAdded`、`onTaskUpdated`、`onTaskCompleted`、`onTaskRemoved`、`onReminderDue`、`onPinModeChanged`、`onLockedChanged`。
2. 用同一套 Qt 工具链编译成 `.dll`（CMake 的 `MODULE` 库），需要包含 `src/` 目录。
3. 把生成的 `TodoExamplePlugin.dll` 放到 **exe 同目录的 `plugins/`** 下（例如 `build/Desktop_Qt_6_12_1_MSVC2022_64bit_Release/plugins/`）。
4. 启动后看 `todo.log` 里的 `plugin loaded: ExamplePlugin 1.0 ...` 与 `[ExamplePlugin]` 日志。

`TodoExtension` 接口的 IID 带版本号：`org.euchien.MYTODOList.TodoExtension/1.0`。

### 门面 API 清单（QML 用 `Backend.<name>`）

- 任务：`tasks()`、`addTask(title)`、`addTaskWithSchedule(title,dueAt,remindAt)`、`setTaskDone(id,done)`、`setTaskPinned(id,pinned)`、`updateTaskTitle(id,title)`、`updateTaskSchedule(id,dueAt,remindAt)`、`removeTask(id)`、`clearCompleted()`、`reorderTasks(ids)`、`setManualOrder(ids)`、`setSortMode("auto"|"manual")`、`setPinnedManualOrder(ids)`、`setPinnedSortMode("auto"|"manual")`。`tasks()` 返回顺序：置顶组在前，组内未完成在前；置顶组按 `pinnedSortMode`、普通组按 `sortMode` 排序。
- 时间：`parseDateInput(text)`、`parseDateTimeInput(text)`（两者共用 `TimeParser` 同一套自然语言识别：只写日期时截止取当天结束、提醒取 09:00；写明时刻/相对时间时按该时刻）、`formatDue(ms)`、`formatReminder(ms)`、`toDateInput(ms)`、`toDateTimeInput(ms)`、`snoozeReminder(id,minutes)`
- 窗口：`attachWindow(win)`、`startMove(win)`、`startResize(win,edges)`、`setPinMode(mode)`、`setLocked(bool)`、`bringToFront(win)`、`showWindow()`、`toggleWindow()`、`handleCloseRequest(win)`、`quitApp()`
- 属性：`darkMode`、`themeMode`、`autostartEnabled`、`appVersion`、`uiFont`、`iconFont`、`pinMode`、`locked`、`glass`、`sortMode`、`pinnedSortMode`、`trayAvailable`
- 设置：`setThemeMode("system"|"light"|"dark")`、`setAutostartEnabled(bool)`、`refreshAutostart()`

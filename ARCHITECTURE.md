# MYTODOList 架构说明

## 分层与依赖方向

```
QML (qml/Main.qml, TaskEditor.qml, CalendarPopup.qml, TaskRow.qml, FilterTab.qml, ScheduleField.qml, HaloText.qml, Theme.qml)
        │  只通过上下文属性 Backend（AppController 门面）调用
        ▼
src/app/AppController        装配模块、转发调用、暴露稳定 Q_PROPERTY / Q_INVOKABLE / 信号
        │
        ├── src/core/        纯业务逻辑（不依赖 QtQuick / Widgets / Win32）
        │     TaskStore         SQLite CRUD、迁移、排序查询
        │     TimeParser        全角归一化 + 自然语言日期时间解析/格式化（纯函数）
        │     ReminderService   定时轮询 + 触发信号
        │
        └── src/platform/    系统平台层（不依赖任务数据）
              WindowController  无边框拖动/缩放、z-order、毛玻璃、锁定、几何持久化
              TrayController    托盘图标/菜单，发出 toggle/quit 意图信号
              StartupManager    开机自启动（HKCU Run 注册表，只操作当前用户）
```

- `src/api/`：对外数据结构（`TodoTypes.h`）与插件接口（`TodoExtension.h`）。
- `src/app/PluginManager`：用 `QPluginLoader` 扫描 `<exe 目录>/plugins`，把事件转发给实现 `TodoExtension` 的插件；加载失败只写日志。
- QML 不直接访问 SQLite、Win32、QSettings；C++ 模块之间只通过信号/槽和公共接口通信。

## 数据流

- 修改任务：QML → `Backend.addTask/addTaskWithSchedule/setTaskDone/...` → `TaskStore`（SQLite，`todo.db`）→ `AppController` 发 `taskAdded/taskUpdated/taskCompleted/taskRemoved`、`tasksChanged` → QML `Connections` 收到后 `reload()`。
- 提醒：`ReminderService` 每 15s 调 `TaskStore::takeDueReminders()` → 发 `reminderTriggered` → `AppController` 转发给 QML（弹提醒卡片）和插件（`onReminderDue`）。
- 窗口：`WindowController` 用 Win32 `SetWindowPos` 管 z-order（0 普通 / 1 置顶 / 2 贴桌面），`pinMode==2` 时不做系统材质，只靠 QQuickWindow 每像素 alpha 透出桌面（Theme.glass 配色）；`locked` 为真时 `startMove/startResize` 直接返回 false。
- 托盘：`TrayController` 发 `toggleRequested` / `quitRequested`，`AppController` 负责显示/隐藏窗口与退出；窗口 `onClosing` 调 `Backend.handleCloseRequest()`，有托盘时隐藏到托盘。

## 数据与配置文件（都在项目目录）

| 文件 | 用途 |
| --- | --- |
| `todo.db` | SQLite 数据库（`tasks` 表：id/title/done/created_at/due_at/remind_at/reminded/sort_order/pinned） |
| `settings.ini` | `window/geometry`、`window/pinMode`、`window/locked`、`ui/sortMode`（普通组）、`ui/pinnedSortMode`（置顶组） |
| `todo.log` | 运行日志 |

## 扩展点速查

- **改主题/配色**：编辑 `qml/Theme.qml` 的颜色 token（含 `glass` 透明配色与 `textHalo` 描边色）；外观模式 `ui/theme = system|light|dark` 由 `SettingsDialog.qml` → `Backend.setThemeMode()` 持久化，`AppController::darkMode()` 统一裁决。
- **设置与开机自启动**：`qml/SettingsDialog.qml`（标题栏齿轮打开）调用 `Backend.setAutostartEnabled()`；`src/platform/StartupManager.cpp` 写/删 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 的 `MYTODOList` 值（路径含空格自动加引号，读取时校验是否指向当前 exe）。
- **窗口缩放/居中布局**：`Main.qml` 的 `uiScale`（min(width/368, height/580)，0.9–2.2）绑定到 `Theme.uiScale`；`scaledRoot` 统一 scale 整页；内容列宽 `contentWidth = min(width-28, 520)`；`TaskRow` 的标题/徽标以窗口中线居中（文字列 `textColWidth`）。
- **叠字可读性**：界面文字用 `qml/HaloText.qml`（仅 glass 模式启用 Text.Outline）；输入文字靠 `Theme.inputBg` 的局部不透明度保证可读。
- **改日期/提醒写法**：改 `src/core/TimeParser.cpp`（纯函数，截止与提醒共用 `parseImpl`，用 `--selftest` 回归）；输入行 UI 复用 `qml/ScheduleField.qml`。
- **改排序规则**：改 `src/core/TaskStore.cpp` 的 `taskLess()` 比较器（`tasks()` 读全表后用 `std::stable_sort` 排序）。排序键依次为：置顶优先（`pinned`）、未完成优先（`done`）、组内排序模式（置顶组取 `pinnedSortMode`，普通组取 `sortMode`；auto=截止日期优先且无截止在后，manual=`sort_order`）、`sortOrder`/`id` 兜底。
- **改置顶/分组交互**：`AppController` 暴露 `setTaskPinned(id,bool)`、`pinnedSortMode` 属性、`setPinnedSortMode(mode)`、`setPinnedManualOrder(ids)`；`Main.qml` 的置顶栏、`startDrag/moveDrag/finishDrag` 按 `pinned+done` 分组启用与校验，拖拽结束调 `reorderTasks()` 只写 `sort_order`、不切换另一组排序模式。
- **加窗口行为**：改 `src/platform/WindowController.cpp`。
- **加任务字段/表结构**：`src/core/TaskStore.cpp`（建表 + `migrate()` 补列），并在 `src/api/TodoTypes.h` 与 QML 里同步。
- **挂外部回调/插件**：实现 `TodoExtension`，编译成 `.dll` 放到 exe 旁的 `plugins/` 目录；或直接连接 `Backend` 的门面信号。

## 测试钩子

- `--selftest [--selftest-db=<path>]`：无 GUI 自检（TimeParser 用例 + TaskStore CRUD/置顶/分组排序；`--selftest-db` 可指定数据库以验证旧库迁移）
- `--smoke-test --wait-ms=<ms>`：启动后自动退出
- `--shot=<png> --wait-ms=<ms>`：启动后抓窗口截图并退出
- 环境变量 `TODO_WIDGET_DARK=1`：强制深色主题

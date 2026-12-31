# MYTODOList 架构说明

## 分层与依赖方向

```
QML (Main.qml, TodayView.qml, CalendarView.qml, DailyRoutineDialog.qml, DailyTaskDialog.qml, TaskEditor.qml, CalendarPopup.qml, TaskRow.qml, FilterTab.qml, ScheduleField.qml, HaloText.qml, Theme.qml)
        │  只通过上下文属性 Backend（AppController 门面）调用
        ▼
src/app/AppController        装配模块、转发调用、暴露稳定 Q_PROPERTY / Q_INVOKABLE / 信号
        │
        ├── src/core/        纯业务逻辑（不依赖 QtQuick / Widgets / Win32）
        │     TaskStore         SQLite 任务 CRUD、迁移、置顶/分组排序、区间查询
        │     DailyStore        SQLite 每日固定日程 / 每日重复待办 / 完成记录
        │     TimeParser        全角归一化 + 自然语言日期时间与时刻解析/格式化（纯函数）
        │     ReminderService   定时轮询任务与固定日程提醒，发触发信号
        │
        └── src/platform/    系统平台层（不依赖任务数据）
              WindowController  无边框拖动/缩放、z-order、毛玻璃、锁定、几何持久化
              TrayController    托盘图标/菜单，发出 toggle/quit 意图信号
              StartupManager    开机自启动（HKCU Run 注册表，只操作当前用户）
```

- `src/api/`：对外数据结构（`TodoTypes.h`、`DailyTypes.h`）与插件接口（`TodoExtension.h`）。
- `src/app/PluginManager`：用 `QPluginLoader` 扫描 `<exe 目录>/plugins`，把事件转发给实现 `TodoExtension` 的插件；加载失败只写日志。
- QML 不直接访问 SQLite、Win32、QSettings；C++ 模块之间只通过信号/槽和公共接口通信。
- `TaskStore` 与 `DailyStore` 各自持有一个 SQLite 连接（`todo_connection` / `daily_connection`），指向同一个 `todo.db`，使用 WAL 模式，表互不重叠。

## 数据流

- **视图**：`Backend.viewMode`（`tasks` / `today` / `calendar`）持久化到 `settings.ini` 的 `ui/viewMode`；`Main.qml` 的 `viewSwitch` 三个下划线页签调用 `Backend.setViewMode()`；`Main.qml` 根据 `viewMode` 显示待办区、`TodayView` 或 `CalendarView`，`reload()` 会同时刷新任务列表、今日数据与日历数据。
- **修改任务**：QML → `Backend.addTask/addTaskWithSchedule/setTaskDone/...` → `TaskStore`（SQLite，`todo.db`）→ `AppController` 发 `taskAdded/taskUpdated/taskCompleted/taskRemoved`、`tasksChanged` → QML `Connections` 收到后 `reload()`。
- **今日任务模式**：`TodayView.refresh()` 调 `Backend.tasks()` 和 `Backend.dailyTasks()`，按本地当天 00:00–24:00 过滤：今天到期的普通待办（含已完成）、已逾期且未完成的普通待办、启用的每日重复待办；无截止日期与已完成的逾期任务不显示。普通待办勾选走 `setTaskDone`，每日重复待办勾选走 `setDailyTaskDone(id, done)` → `DailyStore` 对当天的 `daily_task_log` 行插入或删除 → `dailyTasksChanged` / `tasksChanged` → `reload()`；换一天后 `dateKey` 变化，自然恢复未完成。`TodayView` 内 60 秒 `Timer` 检测本地日期变化并刷新。
- **日历**：`CalendarView.rebuild()` 调 `Backend.tasksBetween(42 天起止毫秒)` 与 `Backend.routines()`；待办按 `due_at` 的本地日期落到月历格，已启用的固定日程每天出现；点击日期更新「当日安排」；点击待办发 `taskEditRequested` 交回 `Main.qml` 打开 `TaskEditor`。
- **每日固定日程**：`DailyRoutineDialog` 增删改 / 启停 `daily_routines`；`ReminderService` 每 15s 调 `DailyStore::takeDueRoutineReminders(now)`，在开始时间起的 30 分钟宽限窗口内触发并写 `reminded_date`，发 `routineReminderTriggered(id,title,startMinute)` → `AppController` 转发 → QML `enqueueRoutineReminder()` 进提醒队列；固定日程提醒卡片只有「知道了」（`dismissReminder()`）；任务提醒逻辑不变。
- **提醒**：`ReminderService` 每 15s 调 `TaskStore::takeDueReminders()` → 发 `reminderTriggered` → `AppController` 转发给 QML（弹提醒卡片）和插件（`onReminderDue`）。
- **窗口**：`WindowController` 用 Win32 `SetWindowPos` 管 z-order（0 普通 / 1 置顶 / 2 贴桌面），`pinMode==2` 时不做系统材质，只靠 QQuickWindow 每像素 alpha 透出桌面（Theme.glass 配色）；DWM 窗口圆角统一设为 `DWMWCP_DONOTROUND`，圆角由 QML 卡片自绘（桌面模式 22px）。`locked` 为真时 `startMove/startResize` 直接返回 false。
- **托盘**：`TrayController` 发 `toggleRequested` / `quitRequested`，`AppController` 负责显示/隐藏窗口与退出；窗口 `onClosing` 调 `Backend.handleCloseRequest()`，有托盘时隐藏到托盘。

## 数据与配置文件（都在项目目录）

| 文件 | 用途 |
| --- | --- |
| `todo.db` | SQLite 数据库：`tasks`（id/title/done/created_at/due_at/remind_at/reminded/sort_order/pinned）；`daily_routines`（id/title/start_minute/end_minute/remind/reminded_date/enabled/sort_order/created_at）；`daily_tasks`（id/title/enabled/sort_order/created_at）；`daily_task_log`（daily_task_id/done_date/completed_at，主键 (daily_task_id, done_date)） |
| `settings.ini` | `window/geometry`、`window/pinMode`、`window/locked`、`ui/sortMode`（普通组）、`ui/pinnedSortMode`（置顶组）、`ui/viewMode`（tasks/today/calendar）、`ui/theme`（system/light/dark） |
| `todo.log` | 运行日志 |

## 扩展点速查

- **改主题/配色**：编辑 `qml/Theme.qml` 的颜色 token：普通模式为 Fluent 配色，`glass` 分支为桌面模式的 Apple 风中性与系统蓝（`surfaceTop/surfaceBottom` 材质渐变、`glassFill/glassFillHover` 半透明填充、`glassSegment` 分段控件选中浮片、`textPrimary/textSecondary/textDisabled`、`accent`、`divider` 等）；外观模式 `ui/theme = system|light|dark` 由 `SettingsDialog.qml` → `Backend.setThemeMode()` 持久化，`AppController::darkMode()` 统一裁决。
- **设置与开机自启动**：`qml/SettingsDialog.qml`（标题栏齿轮打开）调用 `Backend.setAutostartEnabled()`；`src/platform/StartupManager.cpp` 写/删 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 的 `MYTODOList` 值（路径含空格自动加引号，读取时校验是否指向当前 exe）。
- **窗口缩放/居中布局**：`Main.qml` 的 `uiScale`（min(width/368, height/580)，0.9–2.2）绑定到 `Theme.uiScale`；`scaledRoot` 统一 scale 整页；内容列宽 `contentWidth = min(width-28, 520)`；`TaskRow` 的标题/徽标以窗口中线居中（文字列 `textColWidth`）。
- **桌面模式排版 / 字体**：`AppController` 在构造时先 `QFontDatabase::addApplicationFont(":/assets/fonts/NotoSansSC-VF.ttf")` 注册**随 exe 内置的 Noto Sans SC 可变字体**（SIL OFL 1.1，源自 `assets/fonts/NotoSansSC-VF.ttf`，由 `CMakeLists.txt` 的 `qt_add_resources(appMYTODOList "appfonts" ...)` 编译进资源），再挑两套字体——普通模式 `uiFont = Segoe UI Variable Text…`；桌面模式 `desktopFont` 优先取内置字族，资源异常时回退 `SF Pro Text/Display → PingFang SC → MiSans → HarmonyOS Sans SC → Microsoft YaHei UI`。`uiFont()` 按 `m_window->glass()` 返回，Q_PROPERTY 以 `glassChanged` 为 NOTIFY，因此切到桌面模式时所有 `font.family: Backend.uiFont` 绑定即时重排；启动日志先打印 `bundled font: id= ... families= QList("Noto Sans SC", ...)`，再打印 `ui fonts: ... | desktop: ... | icons: ...`（`--selftest` 不构造 AppController，不打印这两行）。
- **叠字可读性**：`qml/HaloText.qml` 仍是统一文字基类，但已不再描边或强制加粗（`style: Text.Normal`）；桌面模式靠 `surfaceTop→surfaceBottom` 的奶白/烟黑半透明渐变材质 + 字号/字重层级（见 README 的表）保证可读。新增文字优先用 `HaloText`，并按语义显式写 `font.pixelSize` / `font.weight`，不要再用 `Theme.glass ? Font.Bold`。
- **改日期/提醒写法**：改 `src/core/TimeParser.cpp`（纯函数，截止与提醒共用 `parseImpl`，用 `--selftest` 回归）；每日固定日程的时刻解析走 `TimeParser::parseTimeOfDay(text, allowEndOfDay)`（支持 HH:mm、H点、八点、早上8点、下午3点半，结束时间 24:00→1440）。输入行 UI 复用 `qml/ScheduleField.qml`。
- **改排序规则**：改 `src/core/TaskStore.cpp` 的 `taskLess()` 比较器（`tasks()` 读全表后用 `std::stable_sort` 排序）。排序键依次为：置顶优先（`pinned`）、未完成优先（`done`）、组内排序模式（置顶组取 `pinnedSortMode`，普通组取 `sortMode`；auto=截止日期优先且无截止在后，manual=`sort_order`）、`sortOrder`/`id` 兜底。
- **改置顶/分组交互**：`AppController` 暴露 `setTaskPinned(id,bool)`、`pinnedSortMode` 属性、`setPinnedSortMode(mode)`、`setPinnedManualOrder(ids)`；`Main.qml` 的置顶栏、`startDrag/moveDrag/finishDrag` 按 `pinned+done` 分组启用与校验，拖拽结束调 `reorderTasks()` 只写 `sort_order`、不切换另一组排序模式。
- **改今日/日历视图**：今日视图在 `qml/TodayView.qml`（分组规则、中心文案、60 秒跨午夜刷新）；日历在 `qml/CalendarView.qml`（月历、当日安排、`Backend.tasksBetween` / `Backend.routines`）；日程数据在 `src/core/DailyStore.*` 与 `src/api/DailyTypes.h`；固定日程提醒在 `ReminderService` + `Main.qml` 的 `reminderOverlay`。
- **加窗口行为**：改 `src/platform/WindowController.cpp`。
- **加任务字段/表结构**：`src/core/TaskStore.cpp`（建表 + `migrate()` 补列），并在 `src/api/TodoTypes.h` 与 QML 里同步；新增每日类数据时在 `DailyStore::init()` 的 `CREATE TABLE IF NOT EXISTS` 里加表。
- **挂外部回调/插件**：实现 `TodoExtension`，编译成 `.dll` 放到 exe 旁的 `plugins/` 目录；或直接连接 `Backend` 的门面信号。

## 测试钩子

- `--selftest [--selftest-db=<path>]`：无 GUI 自检（TimeParser 日期与时刻解析 + TaskStore CRUD/置顶/分组排序/区间查询 + DailyStore 固定日程/每日重复待办/日期重置/提醒窗口；`--selftest-db` 可指定数据库以验证旧库迁移）
- `--smoke-test --wait-ms=<ms>`：启动后自动退出
- `--shot=<png> --wait-ms=<ms>`：启动后抓窗口截图并退出
- `--open-settings`：启动后打开设置弹窗
- 环境变量 `TODO_WIDGET_DARK=1`：强制深色主题

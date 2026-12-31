# MYTODOList

一个用 **Qt 6 / QML** 写的 Windows 桌面待办小组件：无边框、Win11 Fluent 风格、常驻桌面，支持 SQLite 存储、自然语言截止/提醒、日历选择、待办置顶、自动/手动排序、三视图（待办 / 今日 / 日历）、每日重复待办与每日固定日程、系统托盘、到点提醒强制置顶、桌面透明模式与窗口缩放自适应。

![主界面](docs/screenshot.png)

![今日任务模式](docs/today.png)

![日历视图](docs/calendar.png)

## 功能

- **待办管理**：添加、完成、重命名（双击标题）、编辑、删除、清除已完成；SQLite 持久化。
- **三个视图**：标题栏下方「待办 / 今日 / 日历」切换；上次所在视图保存到 settings.ini 的 ui/viewMode，重启后保持。
- **今日任务模式**：打开「今日」后只显示当天要做的事——已逾期且未完成的普通待办（红色逾期）、今天到期的普通待办（含已完成，按截止时间排序）、启用的每日重复待办；不显示无截止日期的待办、已完成的逾期任务和每日固定日程。顶部显示今天日期与「管理每日任务」按钮；跨午夜自动刷新。视图中心显示「知止而后有定，定而后能静，静而后能安，安而后能虑，虑而后能得」：无任务时作为空状态主文案完整居中，有任务时作为淡色背景层。
- **待办输入框占位**：待办视图的输入框为空且未聚焦时显示「有很多值得做的事，有很多值得爱的人」，聚焦即消失。
- **日历视图**：月历（周一为首列，6×7 日期格，含上/下月灰显、今天与选中高亮、‹ › 翻月、「今天」按钮）；有截止日期的待办按本地日期显示圆点，每日固定日程每天显示标记；点击日期后下方「当日安排」列出当天待办（点击可打开 TaskEditor 编辑）与固定日程。
- **每日固定日程**：每天固定时间段（如 08:00–09:00 背单词），每天自动出现在日历中；不参与完成打勾，也不出现在今日任务列表。在日历视图右上角「固定日程」弹窗中新建 / 编辑 / 启停 / 删除（删除二次确认）；时间输入支持 08:00、8点、早上8点、下午3点半等写法，结束时间可填 24:00。
- **每日重复待办**：每天出现、当天可打勾、次日自动重置（如「每天背 20 个单词」）。在今日视图顶部「管理每日任务」弹窗维护（新建 / 改名 / 启停 / 删除，删除会同时清掉完成记录）；启用后在今日视图按当天状态显示并打勾。
- **固定日程提醒**：每条固定日程可单独开启「到开始时间提醒」；到点后弹出提醒卡片并强制把窗口提到最前，卡片标注「每日固定日程」与开始时间，只有「知道了」按钮。当天只提醒一次；如果程序当时未运行，当天开始后 30 分钟内启动仍会补提醒一次，超过 30 分钟不补；修改开始时间或提醒开关后当天可重新提醒。每日重复待办本期不发提醒。
- **提醒**：任务到点后弹出提醒卡片并强制把窗口提到最前，可稍后 5 分钟 / 完成 / 关闭（保持不变）。
- **自然语言时间**：截止时间和提醒都支持 `一分钟后`、`半小时后`、`三小时后`、`明天三点半`、`明早9点`、`明天 09:00`、`12-20`、`2026-12-20 09:30` 等写法，全角数字/标点自动转半角；点日历按钮可以月历选日期。
- **待办置顶**：鼠标悬停待办行，点图钉按钮即可置顶/取消置顶；置顶任务始终排在列表最前（组内未完成在已完成前）。列表上方出现「置顶 N」栏，可独立控制置顶任务的排序：
  - **截止日期**：按截止时间从近到远排列（无截止的在后）；
  - **手动**：置顶行显示拖拽手柄（≡），可只在置顶组内拖动排序。
- **排序**：普通任务默认按截止时间从近到远排列（已完成在后）；底栏可切换到「手动」，此时普通行显示拖拽手柄（≡），拖动即可调整顺序。置顶组与普通组的排序互不影响、拖拽不能跨组；所有排序会持久化。
- **托盘**：关闭按钮或 Alt+F4 隐藏到系统托盘；托盘菜单「显示/隐藏待办」「退出」，双击托盘图标切换窗口。
- **窗口形态**：标题栏可切换 **置顶**（保持在其他窗口之上）/ **桌面**（贴桌面 + 透明透出背景）/ **固定**（禁止鼠标移动和缩放）；窗口位置、大小、模式自动保存。
- **桌面透明模式**：不使用 Windows 不透明 Acrylic 材质，而是每像素 alpha 直接透出桌面；文字加粗 + 描边以保证叠在桌面图片/文字上仍清晰。
- **响应式缩放**：窗口拖动改变大小时，字号、行高、输入框、弹窗按比例缩放；待办列表与输入区水平居中，列表从第一条开始显示。
- **设置**：标题栏齿轮按钮打开设置弹窗，可切换外观（跟随系统 / 浅色 / 深色）与开机自启动，并显示版本号。
- **可扩展**：`src/api/TodoExtension.h` 插件接口 + `src/api/TodoTypes.h`；另附 [ARCHITECTURE.md](ARCHITECTURE.md)、[EXTENSIONS.md](EXTENSIONS.md) 与示例插件 `examples/extension-example/`。

## 直接下载使用（portable）

1. 打开本仓库的 [Releases](../../releases) 页面，下载最新 portable 包（例如 `MYTODOList-v0.1.2-portable.zip`）。
2. 解压到任意**有写入权限**的目录（例如 `D:\Apps\MYTODOList`），双击 `appMYTODOList.exe` 即可运行。
3. 程序为 portable 模式：数据保存在 exe 同目录的 `todo.db`、`settings.ini`、`todo.log` 中（解压目录里的 `portable.flag` 用于启用该模式）；不写安装信息，不需要管理员权限。

系统要求：Windows 10 / 11 x64。压缩包已通过 `windeployqt` 打包 Qt 运行时与 MSVC 运行库，无需另外安装 Qt 或 Visual Studio；如系统提示缺少运行库，请安装最新的 [Microsoft Visual C++ 2015–2022 可再发行组件](https://aka.ms/vs/17/release/vc_redist.x64.exe)。

### 使用提示

- 顶部输入框输入任务后按 Enter 回车直接添加；右侧 `+` 按钮同效；日历图标打开「添加待办」弹窗，可设置截止时间与提醒时间。
- 待办行：左侧复选框完成；鼠标悬停出现图钉、编辑（铅笔）与删除（垃圾桶）按钮，已置顶的图钉常显高亮；在手动排序模式下对应行右侧常显拖拽手柄（≡）。
- 有置顶任务时，筛选栏下方显示「置顶 N · 置顶排序：截止日期 / 手动」；底栏右侧「排序：截止日期 / 手动」只控制普通任务。
- 顶部「待办 / 今日 / 日历」切换视图（下划线样式与筛选 Tab 一致）；待办视图的 + 与日历按钮在页签同一行右侧，输入框在下方铺满。
- 今日视图：顶部右侧「管理每日任务」；已逾期 / 今天到期 / 每日重复 三个分组；每日重复项只可打勾，勾选只影响今天。
- 日历视图：工具栏「‹ 月份 ›」「今天」「固定日程」；点日期切换到当日；「固定日程」弹窗中可启停（开关）与删除（垃圾桶，确认后生效）。
- 窗口右下角 / 四边可拖动改大小；最小窗口 300×380。标题栏「固定」锁定后窗口不能拖动/缩放。
- 关闭窗口不会退出程序，只会隐藏到托盘；从托盘菜单「退出」才真正结束进程。

## 设置

点击标题栏右侧的齿轮按钮（⚙）打开设置弹窗：

- **外观**：`跟随系统`（默认）/ `浅色` / `深色`。切换立即生效并保存到 `settings.ini` 的 `ui/theme`；选择「跟随系统」时，Windows 主题切换会实时跟随。
- **开机自启动**：开启后写入当前用户的启动项 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 的 `MYTODOList` 值，内容为当前 exe 的完整路径（不需要管理员权限）。开机启动后按正常方式显示窗口；移动程序目录后请重新打开一次该开关以更新路径。
- 弹窗显示当前版本号（v0.1.2），点「完成」、按 Esc 或点击遮罩关闭。

![设置界面](docs/settings.png)

## 从源码构建

需要 Qt 6.12+（MSVC 2022 64-bit，包含 Qt Quick / Quick Controls2 / Sql / Widgets / Network 等模块）、CMake 3.30+、Ninja、Visual Studio 2022 生成工具。

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=D:/Qt/6.12.1/msvc2022_64
cmake --build build
```

生成的可执行文件在 `build/appMYTODOList.exe`。开发构建会把 `todo.db / settings.ini / todo.log` 写到项目目录（`MYTODO_PROJECT_DIR` 编译宏）；若要打包 portable 版，在 exe 同目录放一个空的 `portable.flag`，程序会改为把数据写到 exe 同目录。

发布打包命令（在 `build` 目录执行）：

```bat
windeployqt --release --qmldir D:/path/to/MYTODOList/qml appMYTODOList.exe
```

## 自检

```bat
appMYTODOList.exe --selftest                 :: 无界面自检：TimeParser 时刻/日期解析 + TaskStore CRUD/置顶/区间查询 + DailyStore 固定日程/每日重复待办/提醒
appMYTODOList.exe --selftest --selftest-db=path\check.db :: 在指定数据库上自检（可用于旧库迁移验证）
appMYTODOList.exe --smoke-test --wait-ms=1500 :: 启动后自动退出
appMYTODOList.exe --shot=shot.png --wait-ms=1500 :: 启动后抓窗口截图并退出
appMYTODOList.exe --open-settings                 :: 启动后直接打开设置弹窗（配合 --shot 截图）
```

## 目录结构

```
src/api/        TodoTypes.h、DailyTypes.h、TodoExtension.h（公开数据结构与插件接口）
src/core/       TaskStore(SQLite 任务) / DailyStore(固定日程与每日重复待办) / TimeParser(自然语言解析) / ReminderService
src/platform/   WindowController(Win32 z-order/透明/锁定) / TrayController(托盘) / StartupManager(开机自启动注册表)
src/app/        AppController(QML 门面 Backend) / PluginManager
qml/            Main.qml 及可复用组件（TaskRow / ScheduleField / HaloText / TaskEditor / SettingsDialog / CalendarPopup / Theme / FilterTab / TodayView / CalendarView / DailyRoutineDialog / DailyTaskDialog）
examples/       extension-example 插件示例
docs/           README 截图、v8 / v9 路线图（Markdown + Excel）
```

## 开发路线图

- [v8：待办置顶与独立排序（Markdown 总结）](docs/路线图-v8-待办置顶与独立排序.md)
- [v8：待办置顶与独立排序（Excel 原始路线图）](docs/任务路线图-待办小组件v8-待办置顶与独立排序.xlsx)
- [v9：日历视图、今日任务模式与每日重复待办（Markdown 总结）](docs/路线图-v9-日历视图-今日模式与每日重复任务.md)
- [v9：日历视图、今日任务模式与每日重复待办（Excel 原始路线图）](docs/任务路线图-待办小组件v9-日历视图与每日固定日程.xlsx)

## 第三方组件与许可

- 本项目源码采用 **PolyForm Noncommercial License 1.0.0**（仅限非商业用途，禁止商业使用），见 [LICENSE](LICENSE)。商业使用需另行取得作者书面许可。
- 分发包内包含 Qt 6 动态链接库与相关插件，Qt 版权归 The Qt Company Ltd. 及其贡献者所有，按 **LGPL v3**（或 GPL v3，取决于具体模块）授权。Qt 许可说明：https://www.qt.io/licensing/ ；LGPL v3：https://www.gnu.org/licenses/lgpl-3.0.html 。本程序动态链接 Qt，未修改 Qt 代码；如需替换 Qt DLL，直接覆盖包内同名 DLL 即可（允许重新链接）。详见 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)。

## 已知限制

- 仅支持 Windows x64。
- 自然语言日期解析覆盖相对时间、中文日期/时间、星期与常见绝对格式，复杂句子可能无法解析；解析失败会提示格式错误。
- 桌面透明模式是纯每像素透明（非系统模糊）；桌面背景较花时文字通过加粗+描边保持可读，但观感因壁纸而异。
- 固定日程只支持「每天」重复的固定时间段，暂不支持工作日、每周几、每月、农历等规则；固定日程不参与完成打勾。
- 每日重复待办只在「今日」视图显示与勾选，暂不进入日历、待办列表与提醒；只保留按日期完成记录，暂不做连续天数统计。
- 「今日」只按系统当天日期统计，不支持查看任意日期的今日列表；跨午夜后页面最迟一分钟内自动刷新。

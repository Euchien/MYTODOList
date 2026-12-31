# 桌面模式视觉改造 —— 借鉴 Apple 的排版与材质（v10 设计说明）

- 日期：2027-01-01
- 版本：v0.2.0 发布（本设计先落在 0.1.2 工作区，随后随 0.2.0 发布；v0.2.0 补齐了字体内置）
- 范围：**仅 `pinMode == 2`「桌面」模式**（`Theme.glass == true`）。「普通 / 置顶 / 固定」的 Fluent 外观不动。
- 成果：`docs/screenshot.png`（浅色）、`docs/desktop-dark.png`（深色）、`docs/today.png`、`docs/calendar.png` 均为新界面实拍。

![桌面模式 · 浅色](screenshot.png)

## 1. 为什么要改

旧版桌面模式为了压在壁纸上可读，采用了「**所有文字 Bold + 白色描边**」+ 40% 灰白底。可靠，但观感重、层级平：标题和元信息一样粗，描边让字缘发毛，整页像 Windows 高对比主题而不是桌面小组件。

Apple（macOS 小组件 / iOS 提醒事项）的做法相反：**材质负责可读性，字重负责层级**。文字本身不描边，标题 Semibold、正文 Regular/Medium、次要信息更小更灰；背景是柔和的半透明「奶白 / 烟黑」大圆角卡片。

## 2. 落地原则

1. **只动桌面模式**：所有新样式都包在 `Theme.glass` 分支里；普通模式回归逐像素一致。
2. **字体随形态切**：不把字体写死在 QML；由 `AppController::uiFont()` 按 `glass` 返回不同字族，切换即时生效。
3. **先体例后装饰**：先立字号 / 字重层级，再动圆角、胶囊、色彩；不为了「像苹果」牺牲 300×380 小窗与既有功能。
4. **可读性来自材质，不来自描边**：桌面材质更「奶」——浅色由顶部约 85% 白渐变到底部约 78% 的冷白，深色由约 85% 烟黑渐变到底部约 78% 的近黑；壁纸颜色仍透上来，但细节干扰被压住。

## 3. 字体与排版（核心）

### 3.1 字体族

| 窗口形态 | 字族（按本机已安装顺序取第一款） |
| --- | --- |
| 普通 / 置顶（`glass == false`） | `Segoe UI Variable Text` → `Segoe UI Variable` → `Segoe UI` → `Microsoft YaHei UI` |
| 桌面（`glass == true`） | **内置 `Noto Sans SC`（随 exe 编译）** → `SF Pro Text` → `SF Pro Display` → `PingFang SC` → `MiSans` → `HarmonyOS Sans SC` → `Microsoft YaHei UI` |

**v0.2.0 起字体已随包内置**（见 `assets/fonts/NotoSansSC-VF.ttf` 与第 7 节）。实测启动日志：

```
bundled font: id= 0 families= QList("Noto Sans SC", "Noto Sans SC Thin", ..., "Noto Sans SC Black", ...)
ui fonts: "Segoe UI Variable Text" | desktop: "Noto Sans SC" | icons: "Segoe Fluent Icons"
```

- 桌面字族候选顺序把**内置字族放第一位**，所以任何 Windows 机器都先用内置 Noto Sans SC，排版一致；仅当字体资源加载失败时才依次回退本机 SF Pro / 苹方 / MiSans / HarmonyOS Sans / 微软雅黑 UI。普通 / 置顶模式仍用系统的 `Segoe UI Variable Text`（Fluent 风格属于 Windows 11 本身）。
- Noto Sans SC 与思源黑体同源（Copyright 2014–2021 Adobe，Reserved Font Name 'Source'），中文干净、几何感接近苹方，且是 100–900 可变字体，一款文件覆盖全部字重；OFL 1.1 允许随软件分发（随附 `assets/fonts/OFL.txt` 与分发包 `licenses/NotoSansSC-OFL.txt`）。
- 图标字体仍是 `Segoe Fluent Icons`（线性图标，风格不冲突）。
- 中文不强行套 SF Pro：SF 不含 CJK，强行西文字体只会让中文回退到雅黑，反倒混杂。桌面模式统一用一款覆盖中西文的字族，混排更整。

### 3.2 字号 / 字重层级

设计基准 1×（368×580 窗口下 `uiScale = 1`），随 `uiScale` 整体等比缩放。

| 角色 | 桌面模式 | 旧版桌面模式 | 应用位置（示例） |
| --- | --- | --- | --- |
| 应用标题 | 16 px · DemiBold 600 · 字距 −0.2 | 13 px · Bold + 描边 | 标题栏「待办事项」 |
| 页面大标题 / 日期 | 16–17 px · DemiBold 600 · 字距 −0.1 ~ −0.2 | 13 px · Bold | 今日「1月1日 周五」、日历「2027年1月」、提醒卡片标题 17 px、弹窗标题 17 px |
| 分组小标题 | 12 px · DemiBold 600 · 字距 +0.3 | 11 px · Bold | 「已逾期 · N」「今天到期 · N」「每日重复 · N」「置顶 N」 |
| 导航 / 页签 / 模式按钮 | 12–13 px · Medium 500；选中 DemiBold 600 | 11–13 px · Bold | 置顶 / 桌面 / 固定、待办 / 今日 / 日历、设置弹窗外观三选一 |
| 待办标题 / 列表主文案 | 14–15 px · Medium 500 · 字距 −0.1 | 14 px · Bold | TaskRow 标题 15 px；日历条目 / 每日任务管理行 14 px |
| 正文 / 设置项 | 13–15 px · Medium 500 | 12–13 px · Bold | 「开机自启动」15 px、日历「当日安排」条目 13 px |
| 次要信息 | 12–13 px · Regular 400 | 11–12 px · Bold | 截止 / 提醒徽标 12 px、弹窗说明 12 px、页脚统计 12 px |
| 链接 / 文字按钮 | 12–13 px · Medium 500 | 11–12 px · Bold | 清除已完成、管理每日任务、固定日程、排序切换 |
| 输入框文字 | 14–15 px · Regular 400 | 14 px · Bold | 主输入框 15 px、弹窗输入 15 px |
| 按钮文字 | 13 px · Medium ~ DemiBold | 12 px · Bold | 提醒卡片「稍后 5 分钟 / 完成 / 关闭 / 知道了」、保存 / 取消 / 删除 |

三条规则：

- **越大的字越重，越小的字越轻**：只有 16–17 px 的标题与 12 px 的分组标签用 DemiBold；正文 Medium；说明文字 Regular。旧版「一律 Bold」被彻底移除（`grep Font.Bold qml/*.qml` 结果为空）。
- **字距只在大字上收紧**：16–17 px 标题 −0.1 ~ −0.2 px；12 px 分组标签 +0.3 px 防止小字发糊；西文数字（时间、日期）在正文里保持默认。
- **输入 / 可编辑文字不加粗**：`TextInput` 一律 Regular，光标与文字同级，更接近 macOS 的搜索框体感。

### 3.3 描边去哪了

- `qml/HaloText.qml` 仍是全应用统一文字基类，但只剩 `style: Text.Normal`：不再 `Text.Outline`，不再 `font.weight: Theme.glass ? Font.Bold : ...`。
- 旧 `Theme.textHalo` token 已删除。
- 可读性改由三件事共同保证：① 更实的半透明渐变材质；② 中性色正文（`#1D1D1F` / `#F5F5F7`）与灰阶次要信息；③ 语义字重层级。

## 4. 材质、形状与颜色

| 项 | 普通 / 置顶（不变） | 桌面（新） |
| --- | --- | --- |
| 卡片 | 纯色 `#F3F3F3` / `#202020`，圆角 10，外留 8 px 阴影 | 顶部约 85% → 底部约 78% 纵向渐变（浅色奶白 `#D9FFFFFF → #C7F7F7FA`；深色烟黑 `#D92C2C2E → #C7202022`），圆角 **22**，1 px 白色高光描边；填充内收 1 px 让描边可见 |
| 窗口圆角 | DWMWCP_DONOTROUND | `WindowController` 统一 `DWMWCP_DONOTROUND`，圆角全由 QML 卡片自绘（否则 DWM 会按约 8 px 系统半径先裁掉） |
| 弹窗 | 圆角 8，`#F3F3F3` | 圆角 **20**，接近不透明的 grouped surface（浅 `#F2F2F2F7` / 深 `#F21C1C1E`） |
| 强调色 | `#005FB8` / `#60CDFF` | Apple 系统蓝：浅 `#0066D6`（略加深保证小字对比度）、深 `#64D2FF` |
| 正文 / 次要 / 禁用 | `#1A1A1A / #5D5D5D / #9A9A9A` | `#1D1D1F / #48484A / #86868B`（深色 `#F5F5F7 / #D1D1D6 / #98989D`） |
| 危险色 | `#C42B1C` / `#FF6B6B` | `#D70015` / `#FF6961` |
| 视图切换 待办/今日/日历 | 下划线 Tab，间距 8 | **胶囊分段控件**：轨道 `glassFill`（`#1F767680` / `#3D767680`）整高 30 圆角 15，选中项白色浮片 `glassSegment`（`#F2FFFFFF` / `#59FFFFFF`）内缩 2 px，无下划线、无间隙 |
| 复选框 | 20 px 圆角 4 方框 | **22 px 正圆**，1.6 px 灰色圆环；完成时系统蓝实心 + 白色勾 |
| 主输入框 | 高 36，圆角 4，聚焦时底部 2 px 蓝条 | 高 36，圆角 **12**，聚焦 1 px 系统蓝边框（不再叠底部蓝条）；未聚焦仍保留极淡描边以在奶白材质上界定输入区 |
| `+` / 日历按钮 | 36 px 圆角 4 方块，描边 | `+` 为 **36 px 系统蓝实心圆**（白加号）；日历为 36 px 半透明圆形；无边框 |
| 标题栏模式按钮 / 图标按钮 | 圆角 4 矩形 | 置顶/桌面/固定 圆角 10 胶囊；设置/关闭为圆形热区 |
| 提醒卡片按钮 | 圆角 4 矩形 | 高 30 圆角 15 胶囊；次要按钮 `glassFill`，主按钮系统蓝；关闭为纯文字 |
| 设置弹窗外观三选一 | 三个方形描边按钮 | 高 32 圆角 16 胶囊：未选半透明填充，选中系统蓝 |
| 对话框内输入 / 按钮 | 圆角 4 | 输入圆角 10；保存/取消/删除圆角 15 胶囊 |
| 悬停 | 不透明浅灰 / 深灰 | 半透明中性色（`#14000000` / `#26FFFFFF`；填充型用 `glassFillHover`） |

新增的 Theme token：`surfaceTop`、`surfaceBottom`、`glassFill`、`glassFillHover`、`glassSegment`、`divider`。`Theme.surface` 保留为普通模式纯色（桌面为 `transparent`）。

## 5. 代码改动地图

| 文件 | 改动 |
| --- | --- |
| `src/app/AppController.h/.cpp` | 新增 `m_desktopFont` 与字体择取；`uiFont()` 改为按 `m_window->glass()` 返回；`Q_PROPERTY(uiFont … NOTIFY glassChanged)`；启动日志输出两套字族 |
| `src/platform/WindowController.cpp` | `DWMWA_WINDOW_CORNER_PREFERENCE` 统一为 `DWMWCP_DONOTROUND`（桌面模式圆角交给 QML 22 px 自绘） |
| `qml/Theme.qml` | 重写 glass 分支配色 / 材质 token；新增 `surfaceTop/surfaceBottom/glassFill/glassFillHover/glassSegment/divider`；移除 `textHalo` |
| `qml/HaloText.qml` | 不再描边、不再强制加粗，只作统一 `Text` 基类 |
| `qml/Main.qml` | 卡片 22 px 圆角 + 渐变材质子层；标题 16 DemiBold；模式按钮 12 Medium/DemiBold；分段胶囊视图切换；输入框；圆形主按钮；置顶栏 / 筛选 / 页脚；提醒卡片（20 圆角、17 px 标题、胶囊按钮） |
| `qml/TaskRow.qml` | 圆形复选框、15 px Medium 标题、12 px 徽标、胶囊热区、玻璃 hover / 输入改底色 |
| `qml/FilterTab.qml` | 桌面模式选中 DemiBold、未选 Medium（不再全粗） |
| `qml/TodayView.qml` | 日期 17 DemiBold、分组标签 12 DemiBold、管理按钮胶囊；中心文案玻璃下 16 px；有任务时更淡（opacity 0.10）避免与列表抢字 |
| `qml/CalendarView.qml` | 月份 16 DemiBold、日期格 12 px（今日/选中 DemiBold、其余 Medium）、圆角 10、当日安排标题 15 DemiBold、条目 13 Medium |
| `qml/SettingsDialog.qml`、`qml/TaskEditor.qml`、`qml/ScheduleField.qml`、`qml/CalendarPopup.qml` | 弹窗 20 圆角、标题 16–17 DemiBold、胶囊按钮 / 圆角输入、桌面模式字重与字号 |
| `qml/DailyRoutineDialog.qml`、`qml/DailyTaskDialog.qml` | 同上；删除确认浮层标题 17 DemiBold；玻璃下输入 Regular 15 px |

## 6. 验证证据（2027-01-01 02:29–02:32）

- **构建**：Release、Debug（`Desktop_Qt_6_12_1_MSVC2022_64bit_Debug`）均重新编译通过、0 error。
- **自检**：两份 exe 各自复制到独立 portable 目录运行 `--selftest` → `SELFTEST PASS`、退出码 0（自检不构造 AppController，不含字体日志）。
- **字体切换**：桌面模式 GUI 启动日志 `ui fonts: "Segoe UI Variable Text" | desktop: "Noto Sans SC" | icons: "Segoe Fluent Icons"`；`--shot` 截图确认界面以 Noto Sans SC 渲染。
- **界面实拍**：400×700 窗口 @125% DPI（500×875 原始抓图）在 `pinMode=2` 下抓取并人工检查：浅色待办 / 今日 / 日历 / 设置弹窗 / 任务提醒 / 每日固定日程提醒，深色待办 / 今日 / 日历 / 设置弹窗 / 任务提醒。全部合成到同一张柔和壁纸上逐张检查：无文字溢出、无描边、层级清楚；其中待办（浅 / 深）、今日、日历已更新进 `docs/`。
- **QML 运行日志**：上述启动的 `todo.log` 无 warning / TypeError / ReferenceError / 锚点错误。
- **普通模式回归**：修改前后各抓一张 `pinMode=1`、浅色、待办视图的 `--shot`，`ImageChops.difference(...).getbbox() == None`（逐像素完全一致）。
- **隔离**：全部在 `_design_probe/`（portable.flag、合成数据）进行；用户真实 `todo.db`、`settings.ini` 未读写（哈希保持 `45e6311c2927b10b` / `7da0ce4b6586873b`）。
- 已知边界：每日固定日程 / 每日重复待办两个管理弹窗未单独截图实拍（与设置弹窗同一套圆角、字重与胶囊按钮样式，QML 已随主界面加载且日志无错误）；未做真实桌面 DWM 合成器下的屏录（`--shot` 为 QWindow 抓帧；DWM 圆角已统一关闭，圆角由透明像素 + QML 自绘决定）。

## 7. 未做 / 后续可选项

- **字体已内置（v0.2.0 补齐）**：`assets/fonts/NotoSansSC-VF.ttf`（16.95 MiB，SIL OFL 1.1）以 `qt_add_resources(appfonts ...)` 编译进 exe，构造时 `QFontDatabase::addApplicationFont(":/assets/fonts/NotoSansSC-VF.ttf")` 注册，桌面模式不再依赖目标机器是否安装该字体；代价是 exe 从约 1.4 MB 增至约 20.5 MB。普通 / 置顶仍用系统 Segoe UI Variable，图标仍用系统 Segoe Fluent Icons（微软专有，不随包分发）。
- 未改普通 / 置顶模式；v0.2.0 已升版本并发布（实测、包内容与校验值见 `docs/发布说明-v0.2.0.md`）。
- 未新增「字体大小 / 字体族」设置项；当前由窗口形态自动切换。

# 内置字体：Noto Sans SC（可变字体）

- 文件：`NotoSansSC-VF.ttf`（16.95 MiB，字重轴 100–900）
- 来源：Noto Sans SC（与思源黑体同源；Copyright 2014-2021 Adobe，Reserved Font Name 'Source'）
- 许可：SIL Open Font License 1.1，见同目录 `OFL.txt`
- SHA-256：`763146584cf0710223441356b4395e279021b0806c196614377a7a0174ae074a`
- 用途：MYTODOList「桌面」模式（Apple 风）排版的内置字体，保证任意 Windows 机器上的界面一致；普通 / 置顶模式仍使用系统 Segoe UI Variable。
- 字体以 Qt 资源形式编译进可执行文件（资源路径 `:/assets/fonts/NotoSansSC-VF.ttf`），运行时由 `QFontDatabase::addApplicationFont()` 注册。

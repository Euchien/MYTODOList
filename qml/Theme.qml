pragma Singleton
import QtQuick

// Win11 Fluent 配色 token；glass=true（桌面模式）时为半透明毛玻璃配色。
// dark / glass 由 Main.qml 绑定到 Backend.darkMode / Backend.glass。
QtObject {
    id: theme

    property bool dark: false
    property bool glass: false
    property real uiScale: 1.0   // 由 Main.qml 按窗口尺寸实时绑定（0.9–2.2）

    // 桌面模式：不使用 DWM/Acrylic 系统材质，只靠每像素 alpha 直接透出桌面，alpha 越低越透
    readonly property color surface: glass ? (dark ? "#66202020" : "#66F3F3F3")
                                          : (dark ? "#202020" : "#F3F3F3")
    readonly property color surfaceAlt: glass ? (dark ? "#3D2B2B2B" : "#4DFFFFFF")
                                             : (dark ? "#2B2B2B" : "#FFFFFF")
    // 弹窗/浮层底色：桌面模式下也比主窗口更实，避免底下内容干扰弹窗文字
    readonly property color dialogSurface: glass ? (dark ? "#F0202020" : "#F0F3F3F3")
                                                 : (dark ? "#202020" : "#F3F3F3")
    // 桌面透明模式下背景会透上来，文字/强调色进一步拉开对比度
    readonly property color textPrimary: dark ? "#FFFFFF" : (glass ? "#000000" : "#1A1A1A")
    readonly property color textSecondary: dark ? (glass ? "#EDEDED" : "#C5C5C5")
                                                : (glass ? "#222222" : "#5D5D5D")
    readonly property color textDisabled: dark ? (glass ? "#C0C0C0" : "#7A7A7A")
                                              : (glass ? "#5C5C5C" : "#9A9A9A")
    readonly property color accent: dark ? (glass ? "#8ADBFF" : "#60CDFF")
                                         : (glass ? "#003C78" : "#005FB8")
    readonly property color accentText: dark ? "#000000" : "#FFFFFF"
    readonly property color hover: dark ? "#2D2D2D" : "#E8E8E8"
    readonly property color pressed: dark ? "#383838" : "#DEDEDE"
    readonly property color border: glass ? (dark ? "#40FFFFFF" : "#55FFFFFF")
                                         : (dark ? "#3A3A3A" : "#E0E0E0")
    readonly property color controlBorder: dark ? (glass ? "#C8C8C8" : "#9A9A9A")
                                                : (glass ? "#4A4A4A" : "#8A8A8A")
    readonly property color divider: dark ? "#333333" : "#E5E5E5"
    readonly property color rowHover: glass ? (dark ? "#40FFFFFF" : "#55FFFFFF")
                                           : (dark ? "#2D2D2D" : "#EAEAEA")
    // 输入框局部底色更实，保证输入文字压在桌面上也清楚
    readonly property color inputBg: glass ? (dark ? "#B32D2D2D" : "#CCFFFFFF")
                                          : (dark ? "#2D2D2D" : "#FFFFFF")
    // 透明模式文字描边（HaloText）：浅色主题黑字配白晕，深色主题白字配黑晕
    readonly property color textHalo: glass ? (dark ? "#FF000000" : "#FFFFFFFF") : "transparent"
    readonly property color danger: dark ? (glass ? "#FF9E9E" : "#FF6B6B")
                                         : (glass ? "#A01000" : "#C42B1C")
    readonly property color shadow: dark ? "#80000000" : "#33000000"
    readonly property real radius: 10
}

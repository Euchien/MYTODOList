pragma Singleton
import QtQuick

// 配色与材质 token。
// 普通 / 置顶模式：Win11 Fluent 配色；
// glass=true（桌面模式）：借鉴 Apple 的浅色材质、系统蓝与中性灰文字（字体族见 Backend.uiFont）。
// dark / glass 由 Main.qml 绑定到 Backend.darkMode / Backend.glass。
QtObject {
    id: theme

    property bool dark: false
    property bool glass: false
    property real uiScale: 1.0   // 由 Main.qml 按窗口尺寸实时绑定（0.9–2.2）

    // 桌面模式：不使用 DWM/Acrylic 系统材质，只靠每像素 alpha 直接透出桌面。
    // 为了让文字摆脱「整体加粗 + 描边」也能在壁纸上清晰，桌面材质比旧版更「奶」：
    // 由上方约 85% 到下方约 78% 的轻柔纵向渐变，保留壁纸的色彩倾向但压住细节干扰。
    readonly property color surface: glass ? "transparent"
                                          : (dark ? "#202020" : "#F3F3F3")
    readonly property color surfaceTop: glass ? (dark ? "#D92C2C2E" : "#D9FFFFFF")
                                               : (dark ? "#202020" : "#F3F3F3")
    readonly property color surfaceBottom: glass ? (dark ? "#C7202022" : "#C7F7F7FA")
                                                : (dark ? "#202020" : "#F3F3F3")
    readonly property color surfaceAlt: glass ? (dark ? "#40FFFFFF" : "#73FFFFFF")
                                             : (dark ? "#2B2B2B" : "#FFFFFF")
    // 弹窗/浮层底色：桌面模式下接近不透明（Apple 的 grouped background），避免底下内容干扰弹窗文字
    readonly property color dialogSurface: glass ? (dark ? "#F21C1C1E" : "#F2F2F2F7")
                                                 : (dark ? "#202020" : "#F3F3F3")
    // 桌面模式下背景会透上来，文字使用 Apple 的中性色而不是纯黑/纯白
    readonly property color textPrimary: dark ? (glass ? "#F5F5F7" : "#FFFFFF")
                                              : (glass ? "#1D1D1F" : "#1A1A1A")
    readonly property color textSecondary: dark ? (glass ? "#D1D1D6" : "#C5C5C5")
                                                : (glass ? "#48484A" : "#5D5D5D")
    readonly property color textDisabled: dark ? (glass ? "#98989D" : "#7A7A7A")
                                              : (glass ? "#86868B" : "#9A9A9A")
    // Apple 系统蓝（浅色用略深的蓝保证小字号对比度；深色用亮蓝）
    readonly property color accent: dark ? (glass ? "#64D2FF" : "#60CDFF")
                                         : (glass ? "#0066D6" : "#005FB8")
    readonly property color accentText: dark ? "#000000" : "#FFFFFF"
    readonly property color hover: dark ? (glass ? "#26FFFFFF" : "#2D2D2D")
                                        : (glass ? "#14000000" : "#E8E8E8")
    readonly property color pressed: dark ? (glass ? "#3DFFFFFF" : "#383838")
                                          : (glass ? "#24000000" : "#DEDEDE")
    // 半透明中性填充：分段控件轨道、次级按钮（Apple 的 quaternary fill）
    readonly property color glassFill: dark ? "#3D767680" : "#1F767680"
    readonly property color glassFillHover: dark ? "#52767680" : "#2E767680"
    // 分段控件选中的白色浮片
    readonly property color glassSegment: dark ? "#59FFFFFF" : "#F2FFFFFF"
    readonly property color border: glass ? (dark ? "#33FFFFFF" : "#80FFFFFF")
                                         : (dark ? "#3A3A3A" : "#E0E0E0")
    readonly property color controlBorder: dark ? (glass ? "#998E8E93" : "#9A9A9A")
                                                : (glass ? "#998E8E93" : "#8A8A8A")
    readonly property color divider: dark ? (glass ? "#26FFFFFF" : "#333333")
                                          : (glass ? "#1A000000" : "#E5E5E5")
    // 输入框局部底色更实，保证输入文字压在桌面上也清楚
    readonly property color inputBg: glass ? (dark ? "#B32C2C2E" : "#E6FFFFFF")
                                          : (dark ? "#2D2D2D" : "#FFFFFF")
    readonly property color danger: dark ? (glass ? "#FF6961" : "#FF6B6B")
                                         : (glass ? "#D70015" : "#C42B1C")
    readonly property color shadow: dark ? "#80000000" : "#33000000"
    readonly property real radius: 10
}

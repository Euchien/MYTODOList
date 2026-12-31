import QtQuick
import MYTODOList

// 全应用统一的文字基类。
// 旧版桌面模式靠「整体加粗 + 白色描边」压住壁纸；现在桌面模式改用 Apple 风格的材质底 + 字重层级，
// 文字本身不再描边、也不再被强制加粗——字重与字号由各组件按语义设定（标题 DemiBold、正文 Medium/Normal）。
Text {
    style: Text.Normal
}

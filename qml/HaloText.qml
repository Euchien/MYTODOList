import QtQuick
import MYTODOList

// 桌面透明模式下给文字加描边（浅色主题深字配浅晕、深色主题浅字配深晕），
// 压在背景图片/文字上仍清晰；普通模式不描边。
Text {
    style: Theme.glass ? Text.Outline : Text.Normal
    styleColor: Theme.textHalo
    font.weight: Theme.glass ? Font.Bold : Font.Normal
}

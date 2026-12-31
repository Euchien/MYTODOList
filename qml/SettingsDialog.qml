import QtQuick
import MYTODOList

// 设置弹窗：外观（跟随系统/浅色/深色）、开机自启动、版本号
Item {
    id: root
    anchors.fill: parent
    visible: false
    z: 50

    property string errorText: ""

    function open() {
        errorText = ""
        Backend.refreshAutostart()
        visible = true
    }

    function close() {
        visible = false
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.visible
        onActivated: root.close()
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.glass ? 22 : Theme.radius
        color: "#99000000"
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onClicked: root.close()
    }

    Rectangle {
        id: dialog
        width: Math.min(parent.width - 48, 340)
        height: contentCol.implicitHeight + 40
        anchors.centerIn: parent
        radius: Theme.glass ? 20 : 8
        color: Theme.dialogSurface
        border.width: 1
        border.color: Theme.border

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            hoverEnabled: true
        }

        Column {
            id: contentCol
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 18
            width: parent.width - 36
            spacing: 10

            HaloText {
                text: "设置"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 17 : 15
                font.weight: Font.DemiBold
                font.letterSpacing: Theme.glass ? -0.1 : 0
                color: Theme.textPrimary
            }

            HaloText {
                text: "外观"
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 12 : 11
                font.weight: Theme.glass ? Font.Medium : Font.Normal
                color: Theme.textSecondary
            }

            Item {
                width: parent.width
                height: 32

                Row {
                    anchors.fill: parent
                    spacing: 6
                    Repeater {
                        model: 3
                        delegate: Rectangle {
                            id: modeBtn
                            width: (parent.width - 12) / 3
                            height: 32
                            radius: Theme.glass ? 16 : 4
                            readonly property string modeName: ["system", "light", "dark"][index]
                            readonly property bool selected: Backend.themeMode === modeName
                            color: selected ? Theme.accent
                                           : (Theme.glass ? (modeMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                                                          : (modeMouse.containsMouse ? Theme.hover : Theme.surfaceAlt))
                            border.width: Theme.glass ? 0 : 1
                            border.color: selected ? Theme.accent : Theme.controlBorder

                            HaloText {
                                anchors.centerIn: parent
                                text: ["跟随系统", "浅色", "深色"][index]
                                font.family: Backend.uiFont
                                font.pixelSize: Theme.glass ? 13 : 12
                                font.weight: Theme.glass ? (modeBtn.selected ? Font.DemiBold : Font.Medium)
                                                         : (modeBtn.selected ? Font.DemiBold : Font.Normal)
                                color: modeBtn.selected ? Theme.accentText : Theme.textPrimary
                            }

                            MouseArea {
                                id: modeMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    Backend.setThemeMode(modeBtn.modeName)
                                    root.errorText = ""
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: 1
                color: Theme.divider
            }

            Item {
                width: parent.width
                height: 44

                Column {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    HaloText {
                        text: "开机自启动"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 15 : 13
                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                        color: Theme.textPrimary
                    }

                    HaloText {
                        text: "开机后自动启动并显示窗口"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 12 : 11
                        color: Theme.textSecondary
                    }
                }

                Rectangle {
                    id: switchTrack
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 42
                    height: 24
                    radius: 12
                    color: Backend.autostartEnabled ? Theme.accent : Theme.controlBorder

                    Rectangle {
                        width: 18
                        height: 18
                        radius: 9
                        anchors.verticalCenter: parent.verticalCenter
                        x: Backend.autostartEnabled ? parent.width - width - 3 : 3
                        color: "#FFFFFF"
                        Behavior on x { NumberAnimation { duration: 120 } }
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (!Backend.setAutostartEnabled(!Backend.autostartEnabled))
                                root.errorText = "开机自启动设置失败（可能被系统安全策略阻止）"
                            else
                                root.errorText = ""
                        }
                    }
                }
            }

            HaloText {
                text: "版本 " + Backend.appVersion
                font.family: Backend.uiFont
                font.pixelSize: Theme.glass ? 12 : 11
                color: Theme.textSecondary
            }

            HaloText {
                width: parent.width
                visible: text.length > 0
                wrapMode: Text.Wrap
                text: root.errorText
                font.family: Backend.uiFont
                font.pixelSize: 11
                color: Theme.danger
            }

            Item {
                width: parent.width
                height: 32

                Rectangle {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 64
                    height: 30
                    radius: Theme.glass ? 15 : 4
                    color: okMouse.containsMouse ? Qt.lighter(Theme.accent, 1.1) : Theme.accent

                    HaloText {
                        anchors.centerIn: parent
                        text: "完成"
                        font.family: Backend.uiFont
                        font.pixelSize: 13
                        font.weight: Theme.glass ? Font.DemiBold : Font.Normal
                        color: Theme.accentText
                    }

                    MouseArea {
                        id: okMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.close()
                    }
                }
            }
        }
    }
}

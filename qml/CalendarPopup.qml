import QtQuick
import MYTODOList

// 月历弹窗：用于专门选择日期（截止日期 / 提醒日期）
Item {
    id: root
    anchors.fill: parent
    visible: false
    z: 10

    property int calYear: 2026
    property int calMonth: 1

    signal dateSelected(string isoDate)
    signal cleared()

    function pad2(n) {
        return n < 10 ? "0" + n : "" + n
    }

    function open(y, m) {
        calYear = y
        calMonth = m
        visible = true
    }

    function prevMonth() {
        if (calMonth === 1) {
            calMonth = 12
            calYear -= 1
        } else {
            calMonth -= 1
        }
    }

    function nextMonth() {
        if (calMonth === 12) {
            calMonth = 1
            calYear += 1
        } else {
            calMonth += 1
        }
    }

    function daysInMonth(y, m) {
        return new Date(y, m, 0).getDate()
    }

    function firstWeekday(y, m) {
        const d = new Date(y, m - 1, 1).getDay()
        return d === 0 ? 7 : d // 1=周一 .. 7=周日
    }

    function selectDay(day) {
        const iso = calYear + "-" + pad2(calMonth) + "-" + pad2(day)
        visible = false
        root.dateSelected(iso)
    }

    function selectToday() {
        const t = new Date()
        const iso = t.getFullYear() + "-" + pad2(t.getMonth() + 1) + "-" + pad2(t.getDate())
        visible = false
        root.dateSelected(iso)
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
    }

    Rectangle {
        width: 300
        height: col.implicitHeight + 32
        anchors.centerIn: parent
        radius: Theme.glass ? 20 : 8
        color: Theme.dialogSurface
        border.width: 1
        border.color: Theme.border

        Column {
            id: col
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 16
            width: parent.width - 28
            spacing: 8

            // 年月切换
            Item {
                width: parent.width
                height: 30

                Rectangle {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    width: 28
                    height: 28
                    radius: Theme.glass ? 14 : 4
                    color: prevMouse.containsMouse ? Theme.hover : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "\uE76B"
                        font.family: Backend.iconFont
                        font.pixelSize: 12
                        color: Theme.textPrimary
                    }
                    MouseArea {
                        id: prevMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.prevMonth()
                    }
                }

                Text {
                    anchors.centerIn: parent
                    text: root.calYear + " 年 " + root.calMonth + " 月"
                    font.family: Backend.uiFont
                    font.pixelSize: Theme.glass ? 16 : 14
                    font.weight: Font.DemiBold
                    font.letterSpacing: Theme.glass ? -0.1 : 0
                    color: Theme.textPrimary
                }

                Rectangle {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 28
                    height: 28
                    radius: Theme.glass ? 14 : 4
                    color: nextMouse.containsMouse ? Theme.hover : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "\uE76C"
                        font.family: Backend.iconFont
                        font.pixelSize: 12
                        color: Theme.textPrimary
                    }
                    MouseArea {
                        id: nextMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.nextMonth()
                    }
                }
            }

            // 星期表头
            Row {
                id: weekHeader
                width: parent.width
                spacing: 2

                Repeater {
                    model: ["一", "二", "三", "四", "五", "六", "日"]
                    delegate: Text {
                        width: (weekHeader.width - 6 * weekHeader.spacing) / 7
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 12 : 11
                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                        color: Theme.textSecondary
                    }
                }
            }

            // 日期网格
            Grid {
                id: dayGrid
                width: parent.width
                columns: 7
                rows: 6
                spacing: 2

                Repeater {
                    model: 42
                    delegate: Item {
                        id: cell
                        width: (dayGrid.width - 6 * dayGrid.spacing) / 7
                        height: 30

                        property int dayNumber: index - (root.firstWeekday(root.calYear, root.calMonth) - 1) + 1
                        property bool inMonth: dayNumber >= 1 && dayNumber <= root.daysInMonth(root.calYear, root.calMonth)
                        property bool isToday: {
                            if (!inMonth)
                                return false
                            const t = new Date()
                            return t.getFullYear() === root.calYear
                                    && (t.getMonth() + 1) === root.calMonth
                                    && t.getDate() === dayNumber
                        }

                        Rectangle {
                            anchors.fill: parent
                            radius: Theme.glass ? 10 : 4
                            color: cell.isToday
                                   ? (Theme.glass ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, Theme.dark ? 0.26 : 0.14)
                                                  : (Theme.dark ? "#332D2D2D" : "#1A005FB8"))
                                   : (dayMouse.containsMouse && cell.inMonth ? Theme.hover : "transparent")
                            Text {
                                anchors.centerIn: parent
                                text: cell.inMonth ? cell.dayNumber : ""
                                font.family: Backend.uiFont
                                font.pixelSize: Theme.glass ? 13 : 12
                                font.weight: cell.isToday ? Font.DemiBold : (Theme.glass ? Font.Medium : Font.Normal)
                                color: cell.isToday ? Theme.accent : Theme.textPrimary
                            }
                            MouseArea {
                                id: dayMouse
                                anchors.fill: parent
                                enabled: cell.inMonth
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectDay(cell.dayNumber)
                            }
                        }
                    }
                }
            }

            // 底部按钮
            Item {
                width: parent.width
                height: 30

                Row {
                    anchors.left: parent.left
                    spacing: 6

                    Rectangle {
                        width: 56
                        height: 28
                        radius: Theme.glass ? 14 : 4
                        color: Theme.glass ? (todayMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                                           : (todayMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
                        border.width: Theme.glass ? 0 : 1
                        border.color: Theme.controlBorder
                        Text {
                            anchors.centerIn: parent
                            text: "今天"
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 13 : 12
                            font.weight: Theme.glass ? Font.Medium : Font.Normal
                            color: Theme.textPrimary
                        }
                        MouseArea {
                            id: todayMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.selectToday()
                        }
                    }

                    Rectangle {
                        width: 56
                        height: 28
                        radius: Theme.glass ? 14 : 4
                        color: Theme.glass ? (clearMouse.containsMouse ? Theme.glassFillHover : Theme.glassFill)
                                           : (clearMouse.containsMouse ? Theme.hover : Theme.surfaceAlt)
                        border.width: Theme.glass ? 0 : 1
                        border.color: Theme.controlBorder
                        Text {
                            anchors.centerIn: parent
                            text: "清除"
                            font.family: Backend.uiFont
                            font.pixelSize: Theme.glass ? 13 : 12
                            font.weight: Theme.glass ? Font.Medium : Font.Normal
                            color: Theme.textPrimary
                        }
                        MouseArea {
                            id: clearMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.visible = false
                                root.cleared()
                            }
                        }
                    }
                }

                Rectangle {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 56
                    height: 28
                    radius: Theme.glass ? 14 : 4
                    color: cancelMouse.containsMouse ? Theme.hover : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "取消"
                        font.family: Backend.uiFont
                        font.pixelSize: Theme.glass ? 13 : 12
                        font.weight: Theme.glass ? Font.Medium : Font.Normal
                        color: Theme.textSecondary
                    }
                    MouseArea {
                        id: cancelMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.visible = false
                    }
                }
            }
        }
    }
}

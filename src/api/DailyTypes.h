#pragma once

#include <QMetaType>
#include <QString>
#include <QtGlobal>

// 每日固定日程：每天固定时间段，不参与完成打勾
struct DailyRoutine {
    int id = -1;
    QString title;
    int startMinute = 540;   // 0..1439（00:00..23:59）
    int endMinute = 600;     // 1..1440（00:01..24:00）
    bool remind = false;     // 到开始时间是否提醒
    bool enabled = true;
    int sortOrder = 0;
};

// 每日重复待办：每天出现、当天可勾选、次日自动重置
struct DailyTask {
    int id = -1;
    QString title;
    bool enabled = true;
    bool doneToday = false;
    int sortOrder = 0;
};

Q_DECLARE_METATYPE(DailyRoutine)
Q_DECLARE_METATYPE(DailyTask)

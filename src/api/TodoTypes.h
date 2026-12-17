#pragma once

#include <QMetaType>
#include <QString>
#include <QtGlobal>

// 对外的任务数据结构（供插件/扩展接口与门面信号使用）
struct TodoTask {
    int id = -1;
    QString title;
    bool done = false;
    qint64 createdAt = 0;
    qint64 dueAt = 0;        // 截止时间，毫秒时间戳；0 = 无
    qint64 remindAt = 0;     // 提醒时间，毫秒时间戳；0 = 无
    bool reminded = false;
    int sortOrder = 0;       // 手动排序序号
    bool pinned = false;     // 置顶：始终排在列表最前
};

Q_DECLARE_METATYPE(TodoTask)

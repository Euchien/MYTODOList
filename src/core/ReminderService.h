#pragma once

#include <QObject>
#include <QTimer>

class TaskStore;
class DailyStore;

// 提醒服务：依赖 TaskStore / DailyStore 接口，负责定时轮询与触发信号；不涉及窗口 / UI。
class ReminderService : public QObject
{
    Q_OBJECT
public:
    explicit ReminderService(TaskStore *store, DailyStore *daily = nullptr, QObject *parent = nullptr);

    void start();
    Q_INVOKABLE void checkNow();

signals:
    void reminderTriggered(int id, const QString &title, qint64 dueAt, qint64 remindAt);
    void routineReminderTriggered(int id, const QString &title, int startMinute);

private:
    void check();

    TaskStore *m_store = nullptr;
    DailyStore *m_daily = nullptr;
    QTimer *m_timer = nullptr;
};

#pragma once

#include <QObject>
#include <QTimer>

class TaskStore;

// 提醒服务：只依赖 TaskStore 接口，负责定时轮询与触发信号；不涉及窗口/UI。
class ReminderService : public QObject
{
    Q_OBJECT
public:
    explicit ReminderService(TaskStore *store, QObject *parent = nullptr);

    void start();
    Q_INVOKABLE void checkNow();

signals:
    void reminderTriggered(int id, const QString &title, qint64 dueAt, qint64 remindAt);

private:
    void check();

    TaskStore *m_store = nullptr;
    QTimer *m_timer = nullptr;
};

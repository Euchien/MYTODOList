#pragma once

#include <QList>
#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVariantList>
#include "api/DailyTypes.h"

// 每日事项数据层：每日固定日程（daily_routines）与每日重复待办（daily_tasks + daily_task_log）。
// 独立 SQLite 连接，指向与 Todo 相同的数据库文件；不依赖 UI / 窗口。
class DailyStore : public QObject
{
    Q_OBJECT
public:
    explicit DailyStore(const QString &databasePath, QObject *parent = nullptr);
    ~DailyStore() override;

    bool isOpen() const;

    // --- 每日固定日程 ---
    QVariantList routines() const;
    int addRoutine(const QString &title, int startMinute, int endMinute, bool remind);
    bool updateRoutine(int id, const QString &title, int startMinute, int endMinute, bool remind);
    bool setRoutineEnabled(int id, bool enabled);
    bool removeRoutine(int id);
    // 取出到点且今天还未提醒的日程并标记 reminded_date；
    // 开始后 graceMinutes 分钟内仍会补提醒一次，超过则不补。
    QList<DailyRoutine> takeDueRoutineReminders(qint64 nowMs, int graceMinutes = 30);

    // --- 每日重复待办 ---
    QVariantList dailyTasks(const QString &dateKey = QString()) const;
    int addDailyTask(const QString &title);
    bool updateDailyTaskTitle(int id, const QString &title);
    bool setDailyTaskEnabled(int id, bool enabled);
    bool removeDailyTask(int id);
    bool setDailyTaskDone(int id, const QString &dateKey, bool done);

    QString lastError() const { return m_lastError; }

private:
    void init();

    QSqlDatabase m_db;
    QString m_lastError;
};

#pragma once

#include <QList>
#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVariantList>
#include "api/TodoTypes.h"

// 任务数据层：只负责 SQLite 持久化、迁移与查询排序；不依赖任何 UI/窗口代码。
class TaskStore : public QObject
{
    Q_OBJECT
public:
    explicit TaskStore(const QString &databasePath, QObject *parent = nullptr);
    ~TaskStore() override;

    bool isOpen() const;

    // 排序：置顶组始终在前；组内未完成在前；置顶组按 pinnedSortMode（截止日期/手动），
    // 普通组按 sortMode。auto = 截止日期优先（无截止在后），manual = sort_order。
    QVariantList tasks(const QString &sortMode = QStringLiteral("auto"),
                       const QString &pinnedSortMode = QStringLiteral("auto")) const;
    QVariantList tasksBetween(qint64 fromMs, qint64 toMs) const;
    TodoTask taskById(int id) const;

    int addTask(const QString &title, qint64 dueAt, qint64 remindAt);
    bool setTaskDone(int id, bool done);
    bool setTaskPinned(int id, bool pinned);
    bool updateTitle(int id, const QString &title);
    bool updateSchedule(int id, qint64 dueAt, qint64 remindAt);
    bool removeTask(int id);
    bool clearCompleted();
    bool reorderTasks(const QList<int> &ids);

    // 取出到点且未提醒的任务，并把它们标记为已提醒
    QList<TodoTask> takeDueReminders(qint64 nowMs);
    bool snoozeReminder(int id, int minutes);

    QString lastError() const { return m_lastError; }

private:
    void init();
    void migrate();

    QSqlDatabase m_db;
    QString m_lastError;
};

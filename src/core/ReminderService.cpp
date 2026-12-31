#include "ReminderService.h"

#include <QDateTime>
#include <QDebug>
#include <QList>

#include "DailyStore.h"
#include "TaskStore.h"

ReminderService::ReminderService(TaskStore *store, DailyStore *daily, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_daily(daily)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(15000);
    connect(m_timer, &QTimer::timeout, this, &ReminderService::check);
}

void ReminderService::start()
{
    m_timer->start();
    QTimer::singleShot(2000, this, &ReminderService::check); // 启动后补查一次
}

void ReminderService::checkNow()
{
    check();
}

void ReminderService::check()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_store && m_store->isOpen()) {
        const QList<TodoTask> due = m_store->takeDueReminders(now);
        for (const TodoTask &t : due) {
            qInfo() << "reminder triggered: id=" << t.id << "title=" << t.title
                    << "remindAt=" << t.remindAt;
            emit reminderTriggered(t.id, t.title, t.dueAt, t.remindAt);
        }
    }
    if (m_daily && m_daily->isOpen()) {
        const QList<DailyRoutine> due = m_daily->takeDueRoutineReminders(now);
        for (const DailyRoutine &r : due) {
            qInfo() << "routine reminder triggered: id=" << r.id << "title=" << r.title
                    << "startMinute=" << r.startMinute;
            emit routineReminderTriggered(r.id, r.title, r.startMinute);
        }
    }
}

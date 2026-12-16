#include "ReminderService.h"

#include <QDateTime>
#include <QDebug>
#include <QList>

#include "TaskStore.h"

ReminderService::ReminderService(TaskStore *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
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
    if (!m_store || !m_store->isOpen())
        return;
    const QList<TodoTask> due = m_store->takeDueReminders(QDateTime::currentMSecsSinceEpoch());
    for (const TodoTask &t : due) {
        qInfo() << "reminder triggered: id=" << t.id << "title=" << t.title
                << "remindAt=" << t.remindAt;
        emit reminderTriggered(t.id, t.title, t.dueAt, t.remindAt);
    }
}

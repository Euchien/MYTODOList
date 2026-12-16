#include "exampleplugin.h"

#include <QDebug>

void ExamplePlugin::onTaskAdded(const TodoTask &task)
{
    qInfo() << "[ExamplePlugin] task added:" << task.id << task.title;
}

void ExamplePlugin::onTaskCompleted(const TodoTask &task)
{
    qInfo() << "[ExamplePlugin] task completed:" << task.id << task.title;
}

void ExamplePlugin::onReminderDue(const TodoTask &task)
{
    qInfo() << "[ExamplePlugin] reminder due:" << task.id << task.title;
}

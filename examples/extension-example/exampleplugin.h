#pragma once

#include <QObject>

#include "api/TodoExtension.h"

class ExamplePlugin : public QObject, public TodoExtension
{
    Q_OBJECT
    Q_INTERFACES(TodoExtension)
    Q_PLUGIN_METADATA(IID MYTODO_EXTENSION_IID FILE "exampleplugin.json")

public:
    QString name() const override { return QStringLiteral("ExamplePlugin"); }
    QString version() const override { return QStringLiteral("1.0"); }

    void onTaskAdded(const TodoTask &task) override;
    void onTaskCompleted(const TodoTask &task) override;
    void onReminderDue(const TodoTask &task) override;
};

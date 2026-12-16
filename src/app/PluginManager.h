#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include "api/TodoExtension.h"

class QPluginLoader;

// 插件加载器：扫描目录中的 .dll 并转发任务/提醒/窗口事件到实现 TodoExtension 的插件。
// 任何加载失败只写日志，绝不影响主程序。
class PluginManager : public QObject
{
    Q_OBJECT
public:
    explicit PluginManager(QObject *parent = nullptr);
    ~PluginManager() override;

    void loadFromDirectory(const QString &dir);
    int count() const { return m_extensions.size(); }
    QStringList names() const;

    void notifyTaskAdded(const TodoTask &task);
    void notifyTaskUpdated(const TodoTask &task);
    void notifyTaskCompleted(const TodoTask &task);
    void notifyTaskRemoved(int id);
    void notifyReminderDue(const TodoTask &task);
    void notifyPinModeChanged(int mode);
    void notifyLockedChanged(bool locked);

private:
    QList<QPluginLoader *> m_loaders;
    QList<TodoExtension *> m_extensions;
};

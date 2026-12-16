#include "PluginManager.h"

#include <QDebug>
#include <QDir>
#include <QPluginLoader>

PluginManager::PluginManager(QObject *parent)
    : QObject(parent)
{
}

PluginManager::~PluginManager()
{
    for (QPluginLoader *loader : m_loaders) {
        if (loader)
            loader->unload();
        delete loader;
    }
}

void PluginManager::loadFromDirectory(const QString &dir)
{
    QDir d(dir);
    if (!d.exists()) {
        qInfo() << "plugin dir not found:" << dir;
        return;
    }
    const QStringList files = d.entryList(QDir::Files);
    for (const QString &f : files) {
        const QString filePath = d.absoluteFilePath(f);
        auto *loader = new QPluginLoader(filePath);
        QObject *obj = loader->instance();
        if (!obj) {
            // 不是插件或加载失败：只记日志
            qInfo() << "plugin not loaded:" << f << loader->errorString();
            delete loader;
            continue;
        }
        TodoExtension *ext = qobject_cast<TodoExtension *>(obj);
        if (!ext) {
            qWarning() << "plugin has no TodoExtension interface:" << f;
            loader->unload();
            delete loader;
            continue;
        }
        m_loaders.append(loader);
        m_extensions.append(ext);
        qInfo() << "plugin loaded:" << ext->name() << ext->version() << f;
    }
}

QStringList PluginManager::names() const
{
    QStringList out;
    for (TodoExtension *ext : m_extensions)
        out << ext->name();
    return out;
}

void PluginManager::notifyTaskAdded(const TodoTask &task)
{
    for (TodoExtension *ext : m_extensions)
        ext->onTaskAdded(task);
}

void PluginManager::notifyTaskUpdated(const TodoTask &task)
{
    for (TodoExtension *ext : m_extensions)
        ext->onTaskUpdated(task);
}

void PluginManager::notifyTaskCompleted(const TodoTask &task)
{
    for (TodoExtension *ext : m_extensions)
        ext->onTaskCompleted(task);
}

void PluginManager::notifyTaskRemoved(int id)
{
    for (TodoExtension *ext : m_extensions)
        ext->onTaskRemoved(id);
}

void PluginManager::notifyReminderDue(const TodoTask &task)
{
    for (TodoExtension *ext : m_extensions)
        ext->onReminderDue(task);
}

void PluginManager::notifyPinModeChanged(int mode)
{
    for (TodoExtension *ext : m_extensions)
        ext->onPinModeChanged(mode);
}

void PluginManager::notifyLockedChanged(bool locked)
{
    for (TodoExtension *ext : m_extensions)
        ext->onLockedChanged(locked);
}

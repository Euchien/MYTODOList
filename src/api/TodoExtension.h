#pragma once

#include <QObject>
#include <QString>
#include "TodoTypes.h"

// 插件扩展接口：实现 TodoExtension 并导出为插件（见 examples/extension-example）
// 接口版本写在 IID 末尾，后续不兼容变更时递增。
class TodoExtension
{
public:
    virtual ~TodoExtension() = default;

    virtual QString name() const = 0;
    virtual QString version() const { return QStringLiteral("1.0"); }

    // 扩展钩子：默认空实现，插件按需覆盖
    virtual void onTaskAdded(const TodoTask &) {}
    virtual void onTaskUpdated(const TodoTask &) {}
    virtual void onTaskCompleted(const TodoTask &) {}
    virtual void onTaskRemoved(int /*id*/) {}
    virtual void onReminderDue(const TodoTask &) {}
    virtual void onPinModeChanged(int /*mode*/) {}
    virtual void onLockedChanged(bool /*locked*/) {}
};

#define MYTODO_EXTENSION_IID "org.euchien.MYTODOList.TodoExtension/1.0"
Q_DECLARE_INTERFACE(TodoExtension, MYTODO_EXTENSION_IID)

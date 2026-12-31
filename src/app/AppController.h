#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

#include "api/TodoTypes.h"

class TaskStore;
class DailyStore;
class ReminderService;
class WindowController;
class TrayController;
class PluginManager;

// 应用门面（QML 上下文属性名仍为 Backend）：
// 对外暴露稳定的属性/方法/信号，内部通过装配 core/platform 模块实现，低耦合。
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool darkMode READ darkMode NOTIFY darkModeChanged)
    Q_PROPERTY(QString themeMode READ themeMode NOTIFY themeModeChanged)
    Q_PROPERTY(bool autostartEnabled READ autostartEnabled NOTIFY autostartEnabledChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    // 字体族随窗口形态切换：普通/置顶用 Fluent 字体，桌面模式用苹果风字体栈；切换 pinMode 时发出通知
    Q_PROPERTY(QString uiFont READ uiFont NOTIFY glassChanged)
    Q_PROPERTY(QString iconFont READ iconFont CONSTANT)
    Q_PROPERTY(int pinMode READ pinMode NOTIFY pinModeChanged)
    Q_PROPERTY(bool locked READ locked NOTIFY lockedChanged)
    Q_PROPERTY(bool glass READ glass NOTIFY glassChanged)
    Q_PROPERTY(QString sortMode READ sortMode NOTIFY sortModeChanged)
    Q_PROPERTY(QString pinnedSortMode READ pinnedSortMode NOTIFY pinnedSortModeChanged)
    Q_PROPERTY(QString viewMode READ viewMode NOTIFY viewModeChanged)
    Q_PROPERTY(bool trayAvailable READ trayAvailable CONSTANT)

public:
    explicit AppController(const QString &projectDir, QObject *parent = nullptr);
    ~AppController() override = default;

    bool darkMode() const;
    QString themeMode() const { return m_themeMode; }
    bool autostartEnabled() const { return m_autostartEnabled; }
    QString appVersion() const;
    QString uiFont() const;
    QString iconFont() const { return m_iconFont; }
    int pinMode() const;
    bool locked() const;
    bool glass() const;
    QString sortMode() const { return m_sortMode; }
    QString pinnedSortMode() const { return m_pinnedSortMode; }
    QString viewMode() const { return m_viewMode; }
    bool trayAvailable() const;

    // --- 任务 ---
    Q_INVOKABLE QVariantList tasks() const;
    Q_INVOKABLE QVariantList tasksBetween(qint64 fromMs, qint64 toMs) const;
    Q_INVOKABLE int addTask(const QString &title);
    Q_INVOKABLE int addTaskWithSchedule(const QString &title, qint64 dueAt, qint64 remindAt);
    Q_INVOKABLE bool setTaskDone(int id, bool done);
    Q_INVOKABLE bool setTaskPinned(int id, bool pinned);
    Q_INVOKABLE bool updateTaskTitle(int id, const QString &title);
    Q_INVOKABLE bool updateTaskSchedule(int id, qint64 dueAt, qint64 remindAt);
    Q_INVOKABLE bool removeTask(int id);
    Q_INVOKABLE bool clearCompleted();
    Q_INVOKABLE bool reorderTasks(const QVariantList &ids);
    Q_INVOKABLE bool setManualOrder(const QVariantList &ids);
    Q_INVOKABLE void setSortMode(const QString &mode);
    Q_INVOKABLE bool setPinnedManualOrder(const QVariantList &ids);
    Q_INVOKABLE void setPinnedSortMode(const QString &mode);

    // --- 视图（tasks | today | calendar，持久化到 ui/viewMode）---
    Q_INVOKABLE void setViewMode(const QString &mode);

    // --- 每日固定日程 ---
    Q_INVOKABLE QVariantList routines() const;
    Q_INVOKABLE int addRoutine(const QString &title, int startMinute, int endMinute, bool remind);
    Q_INVOKABLE bool updateRoutine(int id, const QString &title, int startMinute, int endMinute, bool remind);
    Q_INVOKABLE bool setRoutineEnabled(int id, bool enabled);
    Q_INVOKABLE bool removeRoutine(int id);

    // --- 每日重复待办 ---
    Q_INVOKABLE QVariantList dailyTasks() const;
    Q_INVOKABLE int addDailyTask(const QString &title);
    Q_INVOKABLE bool updateDailyTaskTitle(int id, const QString &title);
    Q_INVOKABLE bool setDailyTaskEnabled(int id, bool enabled);
    Q_INVOKABLE bool removeDailyTask(int id);
    Q_INVOKABLE bool setDailyTaskDone(int id, bool done);

    // --- 日期/时间（转给 TimeParser）---
    Q_INVOKABLE qint64 parseDateInput(const QString &text) const;
    Q_INVOKABLE qint64 parseDateTimeInput(const QString &text) const;
    Q_INVOKABLE int parseTimeInput(const QString &text) const;
    Q_INVOKABLE QString formatMinutes(int minutes) const;
    Q_INVOKABLE QString formatDue(qint64 dueAt) const;
    Q_INVOKABLE QString formatReminder(qint64 remindAt) const;
    Q_INVOKABLE QString toDateInput(qint64 dueAt) const;
    Q_INVOKABLE QString toDateTimeInput(qint64 remindAt) const;
    Q_INVOKABLE void snoozeReminder(int id, int minutes);

    // --- 窗口 / 托盘 ---
    Q_INVOKABLE void attachWindow(QObject *window);
    Q_INVOKABLE bool startMove(QObject *window);
    Q_INVOKABLE bool startResize(QObject *window, int edges);
    Q_INVOKABLE void setPinMode(int mode);
    Q_INVOKABLE void setLocked(bool locked);
    Q_INVOKABLE void bringToFront(QObject *window);
    Q_INVOKABLE bool handleCloseRequest(QObject *window);
    Q_INVOKABLE void quitApp();
    Q_INVOKABLE void toggleWindow();
    Q_INVOKABLE void showWindow();

    // --- 设置 ---
    Q_INVOKABLE void setThemeMode(const QString &mode);   // system | light | dark
    Q_INVOKABLE bool setAutostartEnabled(bool enabled);
    Q_INVOKABLE void refreshAutostart();

signals:
    void darkModeChanged();
    void themeModeChanged();
    void autostartEnabledChanged();
    void pinModeChanged();
    void lockedChanged();
    void glassChanged();
    void sortModeChanged();
    void pinnedSortModeChanged();
    void viewModeChanged();
    void routinesChanged();
    void dailyTasksChanged();
    void tasksChanged();

    // 对外扩展信号（QML / 外部 C++ 可连接）
    void taskAdded(const TodoTask &task);
    void taskUpdated(const TodoTask &task);
    void taskCompleted(const TodoTask &task);
    void taskRemoved(int id);
    void reminderTriggered(int id, const QString &title, qint64 dueAt, qint64 remindAt);
    void routineReminderTriggered(int id, const QString &title, int startMinute);

private:
    QString settingsPath() const { return m_projectDir + QStringLiteral("/settings.ini"); }

    QString m_projectDir;
    TaskStore *m_store = nullptr;
    DailyStore *m_daily = nullptr;
    ReminderService *m_reminders = nullptr;
    WindowController *m_window = nullptr;
    TrayController *m_tray = nullptr;
    PluginManager *m_plugins = nullptr;
    QString m_uiFont;
    QString m_desktopFont;
    QString m_iconFont;
    QString m_sortMode = QStringLiteral("auto");
    QString m_pinnedSortMode = QStringLiteral("auto");
    QString m_viewMode = QStringLiteral("tasks");
    QString m_themeMode = QStringLiteral("system");
    bool m_autostartEnabled = false;
};

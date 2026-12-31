#include "AppController.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QSettings>
#include <QStyleHints>
#include <QWindow>

#include "core/DailyStore.h"
#include "core/ReminderService.h"
#include "core/TaskStore.h"
#include "core/TimeParser.h"
#include "platform/StartupManager.h"
#include "platform/TrayController.h"
#include "platform/WindowController.h"
#include "app/PluginManager.h"

namespace {

QString pickFont(const QStringList &candidates)
{
    const QStringList families = QFontDatabase::families();
    for (const QString &name : candidates) {
        for (const QString &f : families) {
            if (f.compare(name, Qt::CaseInsensitive) == 0)
                return f;
        }
    }
    return candidates.constLast();
}

QList<int> toIntList(const QVariantList &ids)
{
    QList<int> out;
    out.reserve(ids.size());
    for (const QVariant &v : ids)
        out << v.toInt();
    return out;
}

} // namespace

AppController::AppController(const QString &projectDir, QObject *parent)
    : QObject(parent)
    , m_projectDir(projectDir)
{
    qRegisterMetaType<TodoTask>("TodoTask");
    qRegisterMetaType<DailyRoutine>("DailyRoutine");
    qRegisterMetaType<DailyTask>("DailyTask");

    // 内置字体：Noto Sans SC 可变字体（SIL OFL 1.1）编译进 Qt 资源，先注册再挑字族。
    // 这样桌面模式在任何 Windows 机器上都能用同一款字体，不依赖系统是否安装。
    const int bundledFontId = QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/NotoSansSC-VF.ttf"));
    const QStringList bundledFamilies = QFontDatabase::applicationFontFamilies(bundledFontId);
    qInfo() << "bundled font: id=" << bundledFontId << "families=" << bundledFamilies;

    m_uiFont = pickFont({"Segoe UI Variable Text", "Segoe UI Variable", "Segoe UI", "Microsoft YaHei UI"});
    // 桌面模式（glass）：借鉴 Apple 系统字体的观感。优先使用随包内置的 Noto Sans SC（与思源黑体同源，
    // 中文干净现代，带 100–900 可变字重）；万一资源加载失败，再依次退回本机 SF Pro / 苹方 / MiSans 等。
    QStringList desktopCandidates;
    if (!bundledFamilies.isEmpty())
        desktopCandidates << bundledFamilies.constFirst();
    desktopCandidates << QStringLiteral("Noto Sans SC") << QStringLiteral("SF Pro Text")
                      << QStringLiteral("SF Pro Display") << QStringLiteral("PingFang SC")
                      << QStringLiteral("MiSans") << QStringLiteral("HarmonyOS Sans SC")
                      << QStringLiteral("Microsoft YaHei UI");
    m_desktopFont = pickFont(desktopCandidates);
    m_iconFont = pickFont({"Segoe Fluent Icons", "Segoe MDL2 Assets"});
    qInfo() << "ui fonts:" << m_uiFont << "| desktop:" << m_desktopFont << "| icons:" << m_iconFont;

    QSettings s(settingsPath(), QSettings::IniFormat);
    m_sortMode = s.value(QStringLiteral("ui/sortMode"), QStringLiteral("auto")).toString();
    if (m_sortMode != QLatin1String("manual"))
        m_sortMode = QStringLiteral("auto");
    m_pinnedSortMode = s.value(QStringLiteral("ui/pinnedSortMode"), QStringLiteral("auto")).toString();
    if (m_pinnedSortMode != QLatin1String("manual"))
        m_pinnedSortMode = QStringLiteral("auto");
    m_viewMode = s.value(QStringLiteral("ui/viewMode"), QStringLiteral("tasks")).toString();
    if (m_viewMode != QLatin1String("today") && m_viewMode != QLatin1String("calendar"))
        m_viewMode = QStringLiteral("tasks");

    m_themeMode = s.value(QStringLiteral("ui/theme"), QStringLiteral("system")).toString();
    if (m_themeMode != QLatin1String("light") && m_themeMode != QLatin1String("dark"))
        m_themeMode = QStringLiteral("system");
    m_autostartEnabled = StartupManager::isEnabled();

    m_store = new TaskStore(projectDir + QStringLiteral("/todo.db"), this);
    m_daily = new DailyStore(projectDir + QStringLiteral("/todo.db"), this);
    m_window = new WindowController(settingsPath(), this);
    m_reminders = new ReminderService(m_store, m_daily, this);
    m_tray = new TrayController(this);
    m_plugins = new PluginManager(this);
    m_plugins->loadFromDirectory(QCoreApplication::applicationDirPath() + QStringLiteral("/plugins"));

    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, [this](Qt::ColorScheme) {
                if (m_themeMode == QLatin1String("system"))
                    emit darkModeChanged();
            });

    connect(m_window, &WindowController::pinModeChanged, this, [this]() {
        emit pinModeChanged();
        m_plugins->notifyPinModeChanged(m_window->pinMode());
    });
    connect(m_window, &WindowController::lockedChanged, this, [this]() {
        emit lockedChanged();
        m_plugins->notifyLockedChanged(m_window->locked());
    });
    connect(m_window, &WindowController::glassChanged, this, &AppController::glassChanged);

    connect(m_reminders, &ReminderService::reminderTriggered, this,
            [this](int id, const QString &title, qint64 dueAt, qint64 remindAt) {
                const TodoTask t = m_store->taskById(id);
                if (t.id > 0)
                    m_plugins->notifyReminderDue(t);
                emit reminderTriggered(id, title, dueAt, remindAt);
            });

    connect(m_reminders, &ReminderService::routineReminderTriggered, this,
            &AppController::routineReminderTriggered);

    connect(m_tray, &TrayController::toggleRequested, this, &AppController::toggleWindow);
    connect(m_tray, &TrayController::quitRequested, this, &AppController::quitApp);

    m_reminders->start();
}

bool AppController::darkMode() const
{
    if (m_themeMode == QLatin1String("dark"))
        return true;
    if (m_themeMode == QLatin1String("light"))
        return false;
    // 跟随系统；保留环境变量作为调试覆盖
    const QByteArray forced = qgetenv("TODO_WIDGET_DARK");
    if (!forced.isEmpty())
        return forced == "1";
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

QString AppController::appVersion() const
{
    return QCoreApplication::applicationVersion();
}

int AppController::pinMode() const { return m_window->pinMode(); }
bool AppController::locked() const { return m_window->locked(); }
bool AppController::glass() const { return m_window->glass(); }
bool AppController::trayAvailable() const { return m_tray && m_tray->isAvailable(); }

QString AppController::uiFont() const
{
    return (m_window && m_window->glass()) ? m_desktopFont : m_uiFont;
}

QVariantList AppController::tasks() const
{
    return m_store->tasks(m_sortMode, m_pinnedSortMode);
}

QVariantList AppController::tasksBetween(qint64 fromMs, qint64 toMs) const
{
    return m_store->tasksBetween(fromMs, toMs);
}

int AppController::addTask(const QString &title)
{
    return addTaskWithSchedule(title, 0, 0);
}

int AppController::addTaskWithSchedule(const QString &title, qint64 dueAt, qint64 remindAt)
{
    const int id = m_store->addTask(title, dueAt, remindAt);
    if (id > 0) {
        const TodoTask t = m_store->taskById(id);
        m_plugins->notifyTaskAdded(t);
        emit taskAdded(t);
        emit tasksChanged();
    }
    return id;
}

bool AppController::setTaskDone(int id, bool done)
{
    const bool ok = m_store->setTaskDone(id, done);
    if (ok) {
        const TodoTask t = m_store->taskById(id);
        if (done) {
            m_plugins->notifyTaskCompleted(t);
            emit taskCompleted(t);
        } else {
            m_plugins->notifyTaskUpdated(t);
            emit taskUpdated(t);
        }
        emit tasksChanged();
    }
    return ok;
}

bool AppController::setTaskPinned(int id, bool pinned)
{
    const bool ok = m_store->setTaskPinned(id, pinned);
    if (ok) {
        const TodoTask t = m_store->taskById(id);
        m_plugins->notifyTaskUpdated(t);
        emit taskUpdated(t);
        emit tasksChanged();
    }
    return ok;
}

bool AppController::updateTaskTitle(int id, const QString &title)
{
    const bool ok = m_store->updateTitle(id, title);
    if (ok) {
        const TodoTask t = m_store->taskById(id);
        m_plugins->notifyTaskUpdated(t);
        emit taskUpdated(t);
        emit tasksChanged();
    }
    return ok;
}

bool AppController::updateTaskSchedule(int id, qint64 dueAt, qint64 remindAt)
{
    const bool ok = m_store->updateSchedule(id, dueAt, remindAt);
    if (ok) {
        const TodoTask t = m_store->taskById(id);
        m_plugins->notifyTaskUpdated(t);
        emit taskUpdated(t);
        emit tasksChanged();
    }
    return ok;
}

bool AppController::removeTask(int id)
{
    const bool ok = m_store->removeTask(id);
    if (ok) {
        m_plugins->notifyTaskRemoved(id);
        emit taskRemoved(id);
        emit tasksChanged();
    }
    return ok;
}

bool AppController::clearCompleted()
{
    const QVariantList all = m_store->tasks(QStringLiteral("auto"));
    QList<int> completed;
    for (const QVariant &v : all) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("done")).toBool())
            completed << m.value(QStringLiteral("id")).toInt();
    }
    const bool ok = m_store->clearCompleted();
    if (ok) {
        for (int id : completed) {
            m_plugins->notifyTaskRemoved(id);
            emit taskRemoved(id);
        }
        emit tasksChanged();
    }
    return ok;
}

bool AppController::reorderTasks(const QVariantList &ids)
{
    const bool ok = m_store->reorderTasks(toIntList(ids));
    if (ok)
        emit tasksChanged();
    return ok;
}

bool AppController::setManualOrder(const QVariantList &ids)
{
    const bool ok = m_store->reorderTasks(toIntList(ids));
    if (!ok)
        return false;
    if (m_sortMode != QLatin1String("manual")) {
        m_sortMode = QStringLiteral("manual");
        QSettings s(settingsPath(), QSettings::IniFormat);
        s.setValue(QStringLiteral("ui/sortMode"), m_sortMode);
        emit sortModeChanged();
    }
    emit tasksChanged();
    return true;
}

void AppController::setSortMode(const QString &mode)
{
    const QString norm = (mode == QLatin1String("manual")) ? QStringLiteral("manual")
                                                            : QStringLiteral("auto");
    if (norm == m_sortMode)
        return;
    m_sortMode = norm;
    QSettings s(settingsPath(), QSettings::IniFormat);
    s.setValue(QStringLiteral("ui/sortMode"), m_sortMode);
    emit sortModeChanged();
    emit tasksChanged();
}

bool AppController::setPinnedManualOrder(const QVariantList &ids)
{
    const bool ok = m_store->reorderTasks(toIntList(ids));
    if (!ok)
        return false;
    if (m_pinnedSortMode != QLatin1String("manual")) {
        m_pinnedSortMode = QStringLiteral("manual");
        QSettings s(settingsPath(), QSettings::IniFormat);
        s.setValue(QStringLiteral("ui/pinnedSortMode"), m_pinnedSortMode);
        emit pinnedSortModeChanged();
    }
    emit tasksChanged();
    return true;
}

void AppController::setPinnedSortMode(const QString &mode)
{
    const QString norm = (mode == QLatin1String("manual")) ? QStringLiteral("manual")
                                                            : QStringLiteral("auto");
    if (norm == m_pinnedSortMode)
        return;
    m_pinnedSortMode = norm;
    QSettings s(settingsPath(), QSettings::IniFormat);
    s.setValue(QStringLiteral("ui/pinnedSortMode"), m_pinnedSortMode);
    emit pinnedSortModeChanged();
    emit tasksChanged();
}

void AppController::setViewMode(const QString &mode)
{
    QString norm = mode;
    if (norm != QLatin1String("today") && norm != QLatin1String("calendar"))
        norm = QStringLiteral("tasks");
    if (norm == m_viewMode)
        return;
    m_viewMode = norm;
    QSettings s(settingsPath(), QSettings::IniFormat);
    s.setValue(QStringLiteral("ui/viewMode"), m_viewMode);
    emit viewModeChanged();
    qInfo() << "view mode:" << m_viewMode;
}

// --- 每日固定日程 ---
QVariantList AppController::routines() const
{
    return m_daily ? m_daily->routines() : QVariantList();
}

int AppController::addRoutine(const QString &title, int startMinute, int endMinute, bool remind)
{
    const int id = m_daily ? m_daily->addRoutine(title, startMinute, endMinute, remind) : -1;
    if (id > 0) {
        emit routinesChanged();
        emit tasksChanged();
    }
    return id;
}

bool AppController::updateRoutine(int id, const QString &title, int startMinute, int endMinute, bool remind)
{
    const bool ok = m_daily && m_daily->updateRoutine(id, title, startMinute, endMinute, remind);
    if (ok) {
        emit routinesChanged();
        emit tasksChanged();
    }
    return ok;
}

bool AppController::setRoutineEnabled(int id, bool enabled)
{
    const bool ok = m_daily && m_daily->setRoutineEnabled(id, enabled);
    if (ok) {
        emit routinesChanged();
        emit tasksChanged();
    }
    return ok;
}

bool AppController::removeRoutine(int id)
{
    const bool ok = m_daily && m_daily->removeRoutine(id);
    if (ok) {
        emit routinesChanged();
        emit tasksChanged();
    }
    return ok;
}

// --- 每日重复待办 ---
QVariantList AppController::dailyTasks() const
{
    return m_daily ? m_daily->dailyTasks() : QVariantList();
}

int AppController::addDailyTask(const QString &title)
{
    const int id = m_daily ? m_daily->addDailyTask(title) : -1;
    if (id > 0) {
        emit dailyTasksChanged();
        emit tasksChanged();
    }
    return id;
}

bool AppController::updateDailyTaskTitle(int id, const QString &title)
{
    const bool ok = m_daily && m_daily->updateDailyTaskTitle(id, title);
    if (ok) {
        emit dailyTasksChanged();
        emit tasksChanged();
    }
    return ok;
}

bool AppController::setDailyTaskEnabled(int id, bool enabled)
{
    const bool ok = m_daily && m_daily->setDailyTaskEnabled(id, enabled);
    if (ok) {
        emit dailyTasksChanged();
        emit tasksChanged();
    }
    return ok;
}

bool AppController::removeDailyTask(int id)
{
    const bool ok = m_daily && m_daily->removeDailyTask(id);
    if (ok) {
        emit dailyTasksChanged();
        emit tasksChanged();
    }
    return ok;
}

bool AppController::setDailyTaskDone(int id, bool done)
{
    const QString today = QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
    const bool ok = m_daily && m_daily->setDailyTaskDone(id, today, done);
    if (ok) {
        emit dailyTasksChanged();
        emit tasksChanged();
    }
    return ok;
}

qint64 AppController::parseDateInput(const QString &text) const
{
    return TimeParser::parseDate(text);
}

qint64 AppController::parseDateTimeInput(const QString &text) const
{
    return TimeParser::parseDateTime(text);
}

int AppController::parseTimeInput(const QString &text) const
{
    return TimeParser::parseTimeOfDay(text, true);
}

QString AppController::formatMinutes(int minutes) const
{
    return TimeParser::formatMinutes(minutes);
}

QString AppController::formatDue(qint64 dueAt) const { return TimeParser::formatDue(dueAt); }
QString AppController::formatReminder(qint64 remindAt) const { return TimeParser::formatReminder(remindAt); }
QString AppController::toDateInput(qint64 dueAt) const { return TimeParser::toDateInput(dueAt); }
QString AppController::toDateTimeInput(qint64 remindAt) const { return TimeParser::toDateTimeInput(remindAt); }

void AppController::snoozeReminder(int id, int minutes)
{
    m_store->snoozeReminder(id, minutes);
}

void AppController::attachWindow(QObject *window)
{
    m_window->attachWindow(window);
}

bool AppController::startMove(QObject *window)
{
    return m_window->startMove(window);
}

bool AppController::startResize(QObject *window, int edges)
{
    return m_window->startResize(window, edges);
}

void AppController::setPinMode(int mode)
{
    m_window->setPinMode(mode);
}

void AppController::setLocked(bool locked)
{
    m_window->setLocked(locked);
}

void AppController::bringToFront(QObject *window)
{
    Q_UNUSED(window);
    m_window->bringToFront();
}

bool AppController::handleCloseRequest(QObject *window)
{
    Q_UNUSED(window);
    if (m_tray && m_tray->isAvailable()) {
        m_window->hideWindow();
        qInfo() << "window hidden to tray";
        return false;
    }
    quitApp();
    return true;
}

void AppController::quitApp()
{
    QCoreApplication::quit();
}

void AppController::toggleWindow()
{
    QWindow *w = m_window->window();
    if (w && w->isVisible() && w->isActive()) {
        m_window->hideWindow();
    } else {
        m_window->showWindow();
    }
}

void AppController::showWindow()
{
    m_window->showWindow();
}

void AppController::setThemeMode(const QString &mode)
{
    QString norm = mode;
    if (norm != QLatin1String("light") && norm != QLatin1String("dark"))
        norm = QStringLiteral("system");
    if (norm == m_themeMode)
        return;
    const bool wasDark = darkMode();
    m_themeMode = norm;
    QSettings s(settingsPath(), QSettings::IniFormat);
    s.setValue(QStringLiteral("ui/theme"), m_themeMode);
    emit themeModeChanged();
    if (darkMode() != wasDark)
        emit darkModeChanged();
    qInfo() << "theme mode:" << m_themeMode << "dark:" << darkMode();
}

bool AppController::setAutostartEnabled(bool enabled)
{
    const bool ok = StartupManager::setEnabled(enabled);
    refreshAutostart();
    return ok;
}

void AppController::refreshAutostart()
{
    const bool now = StartupManager::isEnabled();
    if (now != m_autostartEnabled) {
        m_autostartEnabled = now;
        emit autostartEnabledChanged();
    }
}

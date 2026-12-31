#include "TaskStore.h"

#include <QDateTime>
#include <algorithm>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariantMap>

namespace {

TodoTask taskFromQuery(const QSqlQuery &q)
{
    TodoTask t;
    t.id = q.value(0).toInt();
    t.title = q.value(1).toString();
    t.done = q.value(2).toInt() != 0;
    t.createdAt = q.value(3).toLongLong();
    t.dueAt = q.value(4).toLongLong();
    t.remindAt = q.value(5).toLongLong();
    t.reminded = q.value(6).toInt() != 0;
    t.sortOrder = q.value(7).toInt();
    t.pinned = q.value(8).toInt() != 0;
    return t;
}

// 显式比较器：语义不依赖 SQL 方言，便于单测与后续扩展
bool taskLess(const TodoTask &a, const TodoTask &b,
              const QString &sortMode, const QString &pinnedSortMode)
{
    if (a.pinned != b.pinned)
        return a.pinned;              // 置顶组始终在前
    if (a.done != b.done)
        return !a.done;               // 组内未完成在前
    const QString &mode = a.pinned ? pinnedSortMode : sortMode;
    if (mode == QLatin1String("manual")) {
        if (a.sortOrder != b.sortOrder)
            return a.sortOrder < b.sortOrder;
        return a.id < b.id;
    }
    const bool aNoDue = a.dueAt <= 0;
    const bool bNoDue = b.dueAt <= 0;
    if (aNoDue != bNoDue)
        return bNoDue;                // 有截止日期的在前
    if (a.dueAt != b.dueAt)
        return a.dueAt < b.dueAt;
    if (a.sortOrder != b.sortOrder)
        return a.sortOrder < b.sortOrder;
    return a.id < b.id;
}

QVariantMap taskToVariantMap(const TodoTask &t)
{
    QVariantMap m;
    m.insert(QStringLiteral("id"), t.id);
    m.insert(QStringLiteral("title"), t.title);
    m.insert(QStringLiteral("done"), t.done);
    m.insert(QStringLiteral("createdAt"), t.createdAt);
    m.insert(QStringLiteral("dueAt"), t.dueAt);
    m.insert(QStringLiteral("remindAt"), t.remindAt);
    m.insert(QStringLiteral("reminded"), t.reminded);
    m.insert(QStringLiteral("sortOrder"), t.sortOrder);
    m.insert(QStringLiteral("pinned"), t.pinned);
    return m;
}

} // namespace

TaskStore::TaskStore(const QString &databasePath, QObject *parent)
    : QObject(parent)
{
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("todo_connection"));
    m_db.setDatabaseName(databasePath);
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qWarning() << "Failed to open sqlite database:" << databasePath << m_lastError;
        return;
    }
    init();
}

TaskStore::~TaskStore()
{
    if (m_db.isOpen())
        m_db.close();
    const QString name = m_db.connectionName();
    m_db = QSqlDatabase();
    if (!name.isEmpty())
        QSqlDatabase::removeDatabase(name);
}

bool TaskStore::isOpen() const
{
    return m_db.isOpen();
}

void TaskStore::init()
{
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("PRAGMA journal_mode=WAL")))
        qWarning() << "PRAGMA journal_mode failed:" << q.lastError().text();

    if (!q.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS tasks ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "title TEXT NOT NULL, "
            "done INTEGER NOT NULL DEFAULT 0, "
            "created_at INTEGER NOT NULL, "
            "due_at INTEGER NOT NULL DEFAULT 0, "
            "remind_at INTEGER NOT NULL DEFAULT 0, "
            "reminded INTEGER NOT NULL DEFAULT 0, "
            "sort_order INTEGER NOT NULL DEFAULT 0, "
            "pinned INTEGER NOT NULL DEFAULT 0)"))) {
        m_lastError = q.lastError().text();
        qWarning() << "CREATE TABLE failed:" << m_lastError;
        return;
    }
    migrate();
    qInfo() << "sqlite ready:" << m_db.databaseName();
}

void TaskStore::migrate()
{
    QStringList cols;
    QSqlQuery info(m_db);
    if (!info.exec(QStringLiteral("PRAGMA table_info(tasks)"))) {
        qWarning() << "PRAGMA table_info failed:" << info.lastError().text();
        return;
    }
    while (info.next())
        cols << info.value(1).toString();

    struct Migration {
        const char *name;
        const char *sql;
    };
    const Migration migrations[] = {
        {"due_at", "ALTER TABLE tasks ADD COLUMN due_at INTEGER NOT NULL DEFAULT 0"},
        {"remind_at", "ALTER TABLE tasks ADD COLUMN remind_at INTEGER NOT NULL DEFAULT 0"},
        {"reminded", "ALTER TABLE tasks ADD COLUMN reminded INTEGER NOT NULL DEFAULT 0"},
        {"sort_order", "ALTER TABLE tasks ADD COLUMN sort_order INTEGER NOT NULL DEFAULT 0"},
        {"pinned", "ALTER TABLE tasks ADD COLUMN pinned INTEGER NOT NULL DEFAULT 0"},
    };
    for (const Migration &mg : migrations) {
        if (cols.contains(QLatin1String(mg.name)))
            continue;
        QSqlQuery alter(m_db);
        if (!alter.exec(QLatin1String(mg.sql)))
            qWarning() << "migration failed:" << mg.name << alter.lastError().text();
        else
            qInfo() << "db migrated: added column" << mg.name;
    }
    // 给没有排序值的旧数据一个稳定初始顺序
    QSqlQuery fix(m_db);
    if (fix.exec(QStringLiteral("UPDATE tasks SET sort_order = id WHERE sort_order = 0")))
        if (fix.numRowsAffected() > 0)
            qInfo() << "db migrated: initialised sort_order for" << fix.numRowsAffected() << "tasks";
}

QVariantList TaskStore::tasks(const QString &sortMode, const QString &pinnedSortMode) const
{
    QVariantList list;
    if (!m_db.isOpen())
        return list;

    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("SELECT id, title, done, created_at, due_at, remind_at, reminded, sort_order, pinned "
                               "FROM tasks"))) {
        qWarning() << "SELECT tasks failed:" << q.lastError().text();
        return list;
    }
    QList<TodoTask> all;
    while (q.next())
        all.append(taskFromQuery(q));
    std::stable_sort(all.begin(), all.end(), [&](const TodoTask &a, const TodoTask &b) {
        return taskLess(a, b, sortMode, pinnedSortMode);
    });
    list.reserve(all.size());
    for (const TodoTask &t : all)
        list.append(taskToVariantMap(t));
    return list;
}

QVariantList TaskStore::tasksBetween(qint64 fromMs, qint64 toMs) const
{
    QVariantList list;
    if (!m_db.isOpen())
        return list;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT id, title, done, created_at, due_at, remind_at, reminded, sort_order, pinned "
                             "FROM tasks WHERE due_at > 0 AND due_at >= ? AND due_at < ? "
                             "ORDER BY due_at ASC, id ASC"));
    q.addBindValue(fromMs);
    q.addBindValue(toMs);
    if (!q.exec()) {
        qWarning() << "SELECT tasksBetween failed:" << q.lastError().text();
        return list;
    }
    while (q.next())
        list.append(taskToVariantMap(taskFromQuery(q)));
    return list;
}

TodoTask TaskStore::taskById(int id) const
{
    TodoTask t;
    if (!m_db.isOpen())
        return t;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT id, title, done, created_at, due_at, remind_at, reminded, sort_order, pinned FROM tasks WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next())
        t = taskFromQuery(q);
    return t;
}

int TaskStore::addTask(const QString &title, qint64 dueAt, qint64 remindAt)
{
    const QString t = title.trimmed();
    if (t.isEmpty() || !m_db.isOpen())
        return -1;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO tasks (title, done, created_at, due_at, remind_at, reminded, sort_order) "
        "VALUES (?, 0, ?, ?, ?, 0, (SELECT COALESCE(MAX(sort_order), 0) + 1 FROM tasks))"));
    q.addBindValue(t);
    q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    q.addBindValue(dueAt > 0 ? dueAt : 0);
    q.addBindValue(remindAt > 0 ? remindAt : 0);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        qWarning() << "INSERT task failed:" << m_lastError;
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool TaskStore::setTaskDone(int id, bool done)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET done = ? WHERE id = ?"));
    q.addBindValue(done ? 1 : 0);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE done failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool TaskStore::setTaskPinned(int id, bool pinned)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET pinned = ? WHERE id = ?"));
    q.addBindValue(pinned ? 1 : 0);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE pinned failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool TaskStore::updateTitle(int id, const QString &title)
{
    const QString t = title.trimmed();
    if (t.isEmpty() || !m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET title = ? WHERE id = ?"));
    q.addBindValue(t);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE title failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool TaskStore::updateSchedule(int id, qint64 dueAt, qint64 remindAt)
{
    if (!m_db.isOpen())
        return false;
    const qint64 newDue = dueAt > 0 ? dueAt : 0;
    const qint64 newRemind = remindAt > 0 ? remindAt : 0;

    // 只有提醒时间变了才重置「已提醒」标记
    qint64 oldRemind = 0;
    int oldReminded = 0;
    {
        QSqlQuery sel(m_db);
        sel.prepare(QStringLiteral("SELECT remind_at, reminded FROM tasks WHERE id = ?"));
        sel.addBindValue(id);
        if (sel.exec() && sel.next()) {
            oldRemind = sel.value(0).toLongLong();
            oldReminded = sel.value(1).toInt();
        }
    }
    const int newReminded = (newRemind == oldRemind) ? oldReminded : 0;

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET due_at = ?, remind_at = ?, reminded = ? WHERE id = ?"));
    q.addBindValue(newDue);
    q.addBindValue(newRemind);
    q.addBindValue(newReminded);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE schedule failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool TaskStore::removeTask(int id)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM tasks WHERE id = ?"));
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "DELETE task failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool TaskStore::clearCompleted()
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("DELETE FROM tasks WHERE done = 1"))) {
        qWarning() << "DELETE completed failed:" << q.lastError().text();
        return false;
    }
    return true;
}

bool TaskStore::reorderTasks(const QList<int> &ids)
{
    if (!m_db.isOpen() || ids.isEmpty())
        return false;
    if (!m_db.transaction())
        return false;
    for (int i = 0; i < ids.size(); ++i) {
        QSqlQuery q(m_db);
        q.prepare(QStringLiteral("UPDATE tasks SET sort_order = ? WHERE id = ?"));
        q.addBindValue(i + 1);
        q.addBindValue(ids.at(i));
        if (!q.exec()) {
            qWarning() << "reorder failed:" << q.lastError().text();
            m_db.rollback();
            return false;
        }
    }
    if (!m_db.commit()) {
        qWarning() << "reorder commit failed:" << m_db.lastError().text();
        return false;
    }
    return true;
}

QList<TodoTask> TaskStore::takeDueReminders(qint64 nowMs)
{
    QList<TodoTask> result;
    if (!m_db.isOpen())
        return result;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT id, title, done, created_at, due_at, remind_at, reminded, sort_order, pinned FROM tasks "
        "WHERE done = 0 AND remind_at > 0 AND remind_at <= ? AND reminded = 0 "
        "ORDER BY remind_at ASC, id ASC"));
    q.addBindValue(nowMs);
    if (!q.exec()) {
        qWarning() << "reminder query failed:" << q.lastError().text();
        return result;
    }
    while (q.next())
        result.append(taskFromQuery(q));

    for (const TodoTask &t : result) {
        QSqlQuery u(m_db);
        u.prepare(QStringLiteral("UPDATE tasks SET reminded = 1 WHERE id = ?"));
        u.addBindValue(t.id);
        if (!u.exec())
            qWarning() << "mark reminded failed:" << u.lastError().text();
    }
    return result;
}

bool TaskStore::snoozeReminder(int id, int minutes)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET remind_at = ?, reminded = 0 WHERE id = ?"));
    q.addBindValue(QDateTime::currentMSecsSinceEpoch() + qint64(minutes) * 60000);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "snooze failed:" << q.lastError().text();
        return false;
    }
    return true;
}

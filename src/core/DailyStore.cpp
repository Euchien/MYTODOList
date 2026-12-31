#include "DailyStore.h"

#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariantMap>

namespace {

bool validRoutineRange(int startMinute, int endMinute)
{
    return startMinute >= 0 && startMinute <= 1439 && endMinute >= 1 && endMinute <= 1440
           && startMinute < endMinute;
}

} // namespace

DailyStore::DailyStore(const QString &databasePath, QObject *parent)
    : QObject(parent)
{
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("daily_connection"));
    m_db.setDatabaseName(databasePath);
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        qWarning() << "Failed to open daily sqlite database:" << databasePath << m_lastError;
        return;
    }
    init();
}

DailyStore::~DailyStore()
{
    if (m_db.isOpen())
        m_db.close();
    const QString name = m_db.connectionName();
    m_db = QSqlDatabase();
    if (!name.isEmpty())
        QSqlDatabase::removeDatabase(name);
}

bool DailyStore::isOpen() const
{
    return m_db.isOpen();
}

void DailyStore::init()
{
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("PRAGMA journal_mode=WAL")))
        qWarning() << "PRAGMA journal_mode failed:" << q.lastError().text();

    const QStringList statements = {
        QStringLiteral("CREATE TABLE IF NOT EXISTS daily_routines ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "title TEXT NOT NULL, "
                       "start_minute INTEGER NOT NULL, "
                       "end_minute INTEGER NOT NULL, "
                       "remind INTEGER NOT NULL DEFAULT 0, "
                       "reminded_date TEXT NOT NULL DEFAULT '', "
                       "enabled INTEGER NOT NULL DEFAULT 1, "
                       "sort_order INTEGER NOT NULL DEFAULT 0, "
                       "created_at INTEGER NOT NULL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS daily_tasks ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                       "title TEXT NOT NULL, "
                       "enabled INTEGER NOT NULL DEFAULT 1, "
                       "sort_order INTEGER NOT NULL DEFAULT 0, "
                       "created_at INTEGER NOT NULL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS daily_task_log ("
                       "daily_task_id INTEGER NOT NULL, "
                       "done_date TEXT NOT NULL, "
                       "completed_at INTEGER NOT NULL, "
                       "PRIMARY KEY(daily_task_id, done_date))"),
    };
    for (const QString &sql : statements) {
        if (!q.exec(sql)) {
            m_lastError = q.lastError().text();
            qWarning() << "CREATE daily table failed:" << m_lastError;
            return;
        }
    }
    qInfo() << "daily sqlite ready:" << m_db.databaseName();
}

QVariantList DailyStore::routines() const
{
    QVariantList list;
    if (!m_db.isOpen())
        return list;
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("SELECT id, title, start_minute, end_minute, remind, enabled, sort_order "
                               "FROM daily_routines ORDER BY start_minute ASC, id ASC"))) {
        qWarning() << "SELECT routines failed:" << q.lastError().text();
        return list;
    }
    while (q.next()) {
        QVariantMap m;
        m.insert(QStringLiteral("id"), q.value(0).toInt());
        m.insert(QStringLiteral("title"), q.value(1).toString());
        m.insert(QStringLiteral("startMinute"), q.value(2).toInt());
        m.insert(QStringLiteral("endMinute"), q.value(3).toInt());
        m.insert(QStringLiteral("remind"), q.value(4).toInt() != 0);
        m.insert(QStringLiteral("enabled"), q.value(5).toInt() != 0);
        m.insert(QStringLiteral("sortOrder"), q.value(6).toInt());
        list.append(m);
    }
    return list;
}

int DailyStore::addRoutine(const QString &title, int startMinute, int endMinute, bool remind)
{
    const QString t = title.trimmed();
    if (t.isEmpty() || !m_db.isOpen() || !validRoutineRange(startMinute, endMinute))
        return -1;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO daily_routines (title, start_minute, end_minute, remind, reminded_date, enabled, sort_order, created_at) "
        "VALUES (?, ?, ?, ?, '', 1, (SELECT COALESCE(MAX(sort_order), 0) + 1 FROM daily_routines), ?)"));
    q.addBindValue(t);
    q.addBindValue(startMinute);
    q.addBindValue(endMinute);
    q.addBindValue(remind ? 1 : 0);
    q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        qWarning() << "INSERT routine failed:" << m_lastError;
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool DailyStore::updateRoutine(int id, const QString &title, int startMinute, int endMinute, bool remind)
{
    const QString t = title.trimmed();
    if (t.isEmpty() || !m_db.isOpen() || !validRoutineRange(startMinute, endMinute))
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "UPDATE daily_routines SET title = ?, start_minute = ?, end_minute = ?, remind = ?, "
        "reminded_date = CASE WHEN start_minute <> ? OR remind <> ? THEN '' ELSE reminded_date END "
        "WHERE id = ?"));
    q.addBindValue(t);
    q.addBindValue(startMinute);
    q.addBindValue(endMinute);
    q.addBindValue(remind ? 1 : 0);
    q.addBindValue(startMinute);
    q.addBindValue(remind ? 1 : 0);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE routine failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DailyStore::setRoutineEnabled(int id, bool enabled)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE daily_routines SET enabled = ? WHERE id = ?"));
    q.addBindValue(enabled ? 1 : 0);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE routine enabled failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DailyStore::removeRoutine(int id)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM daily_routines WHERE id = ?"));
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "DELETE routine failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

QList<DailyRoutine> DailyStore::takeDueRoutineReminders(qint64 nowMs, int graceMinutes)
{
    QList<DailyRoutine> result;
    if (!m_db.isOpen())
        return result;
    const QDateTime now = QDateTime::fromMSecsSinceEpoch(nowMs);
    const QString today = now.date().toString(QStringLiteral("yyyy-MM-dd"));
    const int nowMinute = now.time().hour() * 60 + now.time().minute();

    QSqlQuery sel(m_db);
    sel.prepare(QStringLiteral(
        "SELECT id, title, start_minute, end_minute, remind, enabled, sort_order FROM daily_routines "
        "WHERE enabled = 1 AND remind = 1 AND reminded_date <> ? ORDER BY start_minute ASC, id ASC"));
    sel.addBindValue(today);
    if (!sel.exec()) {
        qWarning() << "SELECT due routines failed:" << sel.lastError().text();
        return result;
    }
    while (sel.next()) {
        DailyRoutine r;
        r.id = sel.value(0).toInt();
        r.title = sel.value(1).toString();
        r.startMinute = sel.value(2).toInt();
        r.endMinute = sel.value(3).toInt();
        r.remind = sel.value(4).toInt() != 0;
        r.enabled = sel.value(5).toInt() != 0;
        r.sortOrder = sel.value(6).toInt();
        const bool inWindow = nowMinute >= r.startMinute && nowMinute <= r.startMinute + graceMinutes;
        if (inWindow)
            result.append(r);
    }
    for (const DailyRoutine &r : result) {
        QSqlQuery u(m_db);
        u.prepare(QStringLiteral("UPDATE daily_routines SET reminded_date = ? WHERE id = ?"));
        u.addBindValue(today);
        u.addBindValue(r.id);
        if (!u.exec())
            qWarning() << "mark routine reminded failed:" << u.lastError().text();
    }
    return result;
}

QVariantList DailyStore::dailyTasks(const QString &dateKey) const
{
    QVariantList list;
    if (!m_db.isOpen())
        return list;
    const QString key = dateKey.isEmpty() ? QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"))
                                          : dateKey;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT t.id, t.title, t.enabled, t.sort_order, "
        "(SELECT COUNT(*) FROM daily_task_log l WHERE l.daily_task_id = t.id AND l.done_date = ?) AS done_today "
        "FROM daily_tasks t ORDER BY t.sort_order ASC, t.id ASC"));
    q.addBindValue(key);
    if (!q.exec()) {
        qWarning() << "SELECT daily tasks failed:" << q.lastError().text();
        return list;
    }
    while (q.next()) {
        QVariantMap m;
        m.insert(QStringLiteral("id"), q.value(0).toInt());
        m.insert(QStringLiteral("title"), q.value(1).toString());
        m.insert(QStringLiteral("enabled"), q.value(2).toInt() != 0);
        m.insert(QStringLiteral("sortOrder"), q.value(3).toInt());
        m.insert(QStringLiteral("doneToday"), q.value(4).toInt() > 0);
        list.append(m);
    }
    return list;
}

int DailyStore::addDailyTask(const QString &title)
{
    const QString t = title.trimmed();
    if (t.isEmpty() || !m_db.isOpen())
        return -1;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO daily_tasks (title, enabled, sort_order, created_at) "
        "VALUES (?, 1, (SELECT COALESCE(MAX(sort_order), 0) + 1 FROM daily_tasks), ?)"));
    q.addBindValue(t);
    q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        qWarning() << "INSERT daily task failed:" << m_lastError;
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool DailyStore::updateDailyTaskTitle(int id, const QString &title)
{
    const QString t = title.trimmed();
    if (t.isEmpty() || !m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE daily_tasks SET title = ? WHERE id = ?"));
    q.addBindValue(t);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE daily task title failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DailyStore::setDailyTaskEnabled(int id, bool enabled)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE daily_tasks SET enabled = ? WHERE id = ?"));
    q.addBindValue(enabled ? 1 : 0);
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "UPDATE daily task enabled failed:" << q.lastError().text();
        return false;
    }
    return q.numRowsAffected() > 0;
}

bool DailyStore::removeDailyTask(int id)
{
    if (!m_db.isOpen())
        return false;
    if (!m_db.transaction())
        return false;
    bool ok = true;
    {
        QSqlQuery q(m_db);
        q.prepare(QStringLiteral("DELETE FROM daily_task_log WHERE daily_task_id = ?"));
        q.addBindValue(id);
        if (!q.exec()) {
            qWarning() << "DELETE daily task log failed:" << q.lastError().text();
            ok = false;
        }
    }
    if (ok) {
        QSqlQuery q(m_db);
        q.prepare(QStringLiteral("DELETE FROM daily_tasks WHERE id = ?"));
        q.addBindValue(id);
        if (!q.exec()) {
            qWarning() << "DELETE daily task failed:" << q.lastError().text();
            ok = false;
        } else if (q.numRowsAffected() <= 0) {
            ok = false;
        }
    }
    if (!ok) {
        m_db.rollback();
        return false;
    }
    if (!m_db.commit()) {
        qWarning() << "DELETE daily task commit failed:" << m_db.lastError().text();
        return false;
    }
    return true;
}

bool DailyStore::setDailyTaskDone(int id, const QString &dateKey, bool done)
{
    if (!m_db.isOpen())
        return false;
    const QString key = dateKey.isEmpty() ? QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"))
                                          : dateKey;
    QSqlQuery q(m_db);
    if (done) {
        q.prepare(QStringLiteral("INSERT OR REPLACE INTO daily_task_log (daily_task_id, done_date, completed_at) VALUES (?, ?, ?)"));
        q.addBindValue(id);
        q.addBindValue(key);
        q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    } else {
        q.prepare(QStringLiteral("DELETE FROM daily_task_log WHERE daily_task_id = ? AND done_date = ?"));
        q.addBindValue(id);
        q.addBindValue(key);
    }
    if (!q.exec()) {
        qWarning() << "setDailyTaskDone failed:" << q.lastError().text();
        return false;
    }
    return true;
}

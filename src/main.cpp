#include <QApplication>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>
#include <QTimer>

#include "app/AppController.h"
#include "core/DailyStore.h"
#include "core/TaskStore.h"
#include "core/TimeParser.h"

static QString g_logPath;

static void fileMessageHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    if (g_logPath.isEmpty())
        return;
    QFile f(g_logPath);
    if (!f.open(QIODevice::Append | QIODevice::Text))
        return;
    QTextStream ts(&f);
    char level = 'D';
    switch (type) {
    case QtDebugMsg: level = 'D'; break;
    case QtInfoMsg: level = 'I'; break;
    case QtWarningMsg: level = 'W'; break;
    case QtCriticalMsg: level = 'C'; break;
    case QtFatalMsg: level = 'F'; break;
    }
    ts << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz")
       << " [" << level << "] " << msg << '\n';
}

namespace {

bool runSelftest(const QString &dbPath)
{
    bool ok = true;
    auto check = [&](bool cond, const char *label) {
        if (!cond) {
            ok = false;
            qWarning() << "SELFTEST FAIL:" << label;
        }
    };

    // ---- TimeParser ----
    check(TimeParser::normalize(QStringLiteral("１２－２０ ９：３０")) == QStringLiteral("12-20 9:30"),
          "normalize fullwidth");
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    const qint64 t1 = TimeParser::parseDateTime(QStringLiteral("一分钟后"));
    check(t1 > now && qAbs(t1 - (now + 60000)) < 3000, "一分钟后");

    const qint64 t2 = TimeParser::parseDateTime(QStringLiteral("半小时后"));
    check(t2 > now && qAbs(t2 - (now + 1800000)) < 3000, "半小时后");

    const qint64 t3 = TimeParser::parseDateTime(QStringLiteral("明天三点半"));
    const QDateTime d3 = QDateTime::fromMSecsSinceEpoch(t3);
    check(d3.date() == QDate::currentDate().addDays(1) && d3.time().hour() == 15
              && d3.time().minute() == 30,
          "明天三点半");

    const qint64 t4 = TimeParser::parseDateTime(QStringLiteral("明早9点"));
    const QDateTime d4 = QDateTime::fromMSecsSinceEpoch(t4);
    check(d4.date() == QDate::currentDate().addDays(1) && d4.time().hour() == 9
              && d4.time().minute() == 0,
          "明早9点");

    const qint64 t5 = TimeParser::parseDateTime(QStringLiteral("明天下午3:30"));
    const QDateTime d5 = QDateTime::fromMSecsSinceEpoch(t5);
    check(d5.date() == QDate::currentDate().addDays(1) && d5.time().hour() == 15
              && d5.time().minute() == 30,
          "明天下午3:30");

    const qint64 t6 = TimeParser::parseDateTime(QStringLiteral("２０２６－１２－２０ ０９：３０"));
    const QDateTime d6 = QDateTime::fromMSecsSinceEpoch(t6);
    check(d6.date() == QDate(2026, 12, 20) && d6.time().hour() == 9 && d6.time().minute() == 30,
          "fullwidth absolute 2026-12-20 09:30");

    const qint64 t7 = TimeParser::parseDateTime(QStringLiteral("三小时后"));
    check(t7 > now && qAbs(t7 - (now + 3 * 3600000)) < 3000, "三小时后");

    check(TimeParser::parseDateTime(QStringLiteral("abc")) == -1, "invalid abc");

    const qint64 due = TimeParser::parseDate(QStringLiteral("明天"));
    const QDateTime dd = QDateTime::fromMSecsSinceEpoch(due);
    check(dd.date() == QDate::currentDate().addDays(1) && dd.time().hour() == 23
              && dd.time().minute() == 59,
          "parseDate tomorrow end of day");
    check(TimeParser::formatDue(due) == QStringLiteral("明天"), "formatDue date only");

    // 截止时间复用提醒的自然语言识别：带时刻/相对时间时按该时刻，而不是压成当天结束
    const qint64 dueNatural = TimeParser::parseDate(QStringLiteral("明天三点半"));
    const QDateTime dueNaturalDt = QDateTime::fromMSecsSinceEpoch(dueNatural);
    check(dueNaturalDt.date() == QDate::currentDate().addDays(1)
              && dueNaturalDt.time().hour() == 15 && dueNaturalDt.time().minute() == 30,
          "parseDate natural language tomorrow 15:30");
    check(TimeParser::formatDue(dueNatural) == QStringLiteral("明天 15:30"),
          "formatDue shows explicit time");
    const qint64 dueRelative = TimeParser::parseDate(QStringLiteral("一分钟后"));
    check(dueRelative > now && qAbs(dueRelative - (now + 60000)) < 3000,
          "parseDate relative one minute later");
    check(TimeParser::parseDate(QStringLiteral("２０２６－１２－２０ ０９：３０"))
              == TimeParser::parseDateTime(QStringLiteral("２０２６－１２－２０ ０９：３０")),
          "parseDate fullwidth absolute with time");

    // ---- 时刻解析（每日固定日程用）----
    check(TimeParser::parseTimeOfDay(QStringLiteral("8:00")) == 480, "time 8:00");
    check(TimeParser::parseTimeOfDay(QStringLiteral("08:30")) == 510, "time 08:30");
    check(TimeParser::parseTimeOfDay(QStringLiteral("八点")) == 480, "time 八点");
    check(TimeParser::parseTimeOfDay(QStringLiteral("早上8点")) == 480, "time 早上8点");
    check(TimeParser::parseTimeOfDay(QStringLiteral("下午3点半")) == 930, "time 下午3点半");
    check(TimeParser::parseTimeOfDay(QStringLiteral("3点")) == 900, "time 3点 -> 15:00");
    check(TimeParser::parseTimeOfDay(QStringLiteral("24:00")) == -1, "time 24:00 rejected for start");
    check(TimeParser::parseTimeOfDay(QStringLiteral("24:00"), true) == 1440, "time 24:00 for end");
    check(TimeParser::parseTimeOfDay(QStringLiteral("abc")) == -1, "time invalid abc");
    check(TimeParser::parseTimeOfDay(QStringLiteral("明天")) == -1, "time rejects date word");
    check(TimeParser::formatMinutes(480) == QStringLiteral("08:00"), "formatMinutes 08:00");
    check(TimeParser::formatMinutes(930) == QStringLiteral("15:30"), "formatMinutes 15:30");
    check(TimeParser::formatMinutes(1440) == QStringLiteral("24:00"), "formatMinutes 24:00");

    // ---- TaskStore CRUD + 排序 ----
    TaskStore store(dbPath);
    ok = ok && store.isOpen();

    auto indexOf = [](const QVariantList &list, int id) {
        for (int i = 0; i < list.size(); ++i) {
            if (list.at(i).toMap().value(QStringLiteral("id")).toInt() == id)
                return i;
        }
        return -1;
    };

    const qint64 base = QDateTime::currentMSecsSinceEpoch();
    const int a = store.addTask(QStringLiteral("自检A"), base + 200000, 0);
    const int b = store.addTask(QStringLiteral("自检B"), base + 100000, 0);
    ok = ok && a > 0 && b > 0;
    if (ok) {
        const QVariantList autoList = store.tasks(QStringLiteral("auto"));
        const int ia = indexOf(autoList, a);
        const int ib = indexOf(autoList, b);
        check(ia >= 0 && ib >= 0 && ib < ia, "auto sort by due date (B before A)");
        check(store.reorderTasks({a, b}), "reorderTasks");
        const QVariantList manualList = store.tasks(QStringLiteral("manual"));
        const int ma = indexOf(manualList, a);
        const int mb = indexOf(manualList, b);
        check(ma >= 0 && mb >= 0 && ma < mb, "manual order (A before B)");
        check(store.updateSchedule(a, base + 300000, base + 400000), "updateSchedule");
        const TodoTask ta = store.taskById(a);
        check(ta.dueAt == base + 300000 && ta.remindAt == base + 400000, "schedule readback");
        check(store.setTaskDone(a, true) && store.taskById(a).done, "setTaskDone");
        check(store.updateTitle(a, QStringLiteral("自检A2")) && store.taskById(a).title == QStringLiteral("自检A2"),
              "updateTitle");

        // ---- 置顶与分组排序 ----
        const int c = store.addTask(QStringLiteral("自检C-置顶无截止"), 0, 0);
        const int d = store.addTask(QStringLiteral("自检D-置顶早截止"), base + 50000, 0);
        const int e = store.addTask(QStringLiteral("自检E-置顶晚截止"), base + 90000, 0);
        const int f = store.addTask(QStringLiteral("自检F-普通早截止"), base + 70000, 0);
        check(c > 0 && d > 0 && e > 0 && f > 0, "add pinned test tasks");
        check(store.setTaskPinned(c, true) && store.setTaskPinned(d, true)
                  && store.setTaskPinned(e, true), "setTaskPinned");
        check(store.taskById(c).pinned && store.taskById(d).pinned && store.taskById(e).pinned,
              "pinned readback");
        check(!store.taskById(b).pinned && !store.taskById(f).pinned, "normal tasks not pinned");

        // 两组都按截止日期：置顶组在前（组内：D<E<C 无截止在后），普通未完成在前（F<B），已完成 A 最后
        const QVariantList pinAuto = store.tasks(QStringLiteral("auto"), QStringLiteral("auto"));
        const int pa = indexOf(pinAuto, a), pb = indexOf(pinAuto, b), pc = indexOf(pinAuto, c);
        const int pd = indexOf(pinAuto, d), pe = indexOf(pinAuto, e), pf = indexOf(pinAuto, f);
        check(pd >= 0 && pe >= 0 && pc >= 0 && pf >= 0 && pb >= 0 && pa >= 0
                  && pd < pe && pe < pc && pc < pf && pf < pb && pb < pa,
              "pinned group first, pinned auto by due, normal auto by due");

        // 置顶组手动（普通组仍按截止）：置顶顺序 C<E<D，普通保持 F<B<A（不受置顶手动影响）
        check(store.reorderTasks({c, e, d, f, b, a}), "reorder pinned manual");
        const QVariantList pinManual = store.tasks(QStringLiteral("auto"), QStringLiteral("manual"));
        check(indexOf(pinManual, c) < indexOf(pinManual, e)
                  && indexOf(pinManual, e) < indexOf(pinManual, d)
                  && indexOf(pinManual, d) < indexOf(pinManual, f)
                  && indexOf(pinManual, f) < indexOf(pinManual, b)
                  && indexOf(pinManual, b) < indexOf(pinManual, a),
              "pinned manual order, normal group stays auto");

        // 普通组手动（置顶组仍自动）：普通顺序 B<F<A；置顶组仍按截止 D<E<C
        check(store.reorderTasks({c, e, d, b, f, a}), "reorder normal manual");
        const QVariantList normalManual = store.tasks(QStringLiteral("manual"), QStringLiteral("auto"));
        check(indexOf(normalManual, d) < indexOf(normalManual, e)
                  && indexOf(normalManual, e) < indexOf(normalManual, c)
                  && indexOf(normalManual, c) < indexOf(normalManual, b)
                  && indexOf(normalManual, b) < indexOf(normalManual, f)
                  && indexOf(normalManual, f) < indexOf(normalManual, a),
              "normal manual order, pinned group stays auto");

        // 两组都手动：各自独立（C<E<D / B<F<A）
        const QVariantList bothManual = store.tasks(QStringLiteral("manual"), QStringLiteral("manual"));
        check(indexOf(bothManual, c) < indexOf(bothManual, e)
                  && indexOf(bothManual, e) < indexOf(bothManual, d)
                  && indexOf(bothManual, d) < indexOf(bothManual, b)
                  && indexOf(bothManual, b) < indexOf(bothManual, f)
                  && indexOf(bothManual, f) < indexOf(bothManual, a),
              "both groups manual independently");

        // 取消置顶后回到普通组（按普通 auto 的截止顺序 F<B<A...；D 有更早截止应进普通未完成最前）
        check(store.setTaskPinned(d, false) && !store.taskById(d).pinned, "unpin task");
        const QVariantList afterUnpin = store.tasks(QStringLiteral("auto"), QStringLiteral("manual"));
        check(indexOf(afterUnpin, d) < indexOf(afterUnpin, f)
                  && indexOf(afterUnpin, f) < indexOf(afterUnpin, b)
                  && indexOf(afterUnpin, c) < indexOf(afterUnpin, e)
                  && indexOf(afterUnpin, e) < indexOf(afterUnpin, d),
              "unpin moves task into normal group");
        store.removeTask(c);
        store.removeTask(d);
        store.removeTask(e);
        store.removeTask(f);
    }
    store.removeTask(a);
    store.removeTask(b);
    const QVariantList left = store.tasks(QStringLiteral("auto"));
    check(indexOf(left, a) < 0 && indexOf(left, b) < 0, "cleanup test tasks");

    // ---- tasksBetween 区间查询（左闭右开）----
    {
        const int g = store.addTask(QStringLiteral("自检G-区间起点"), base + 1000, 0);
        const int h = store.addTask(QStringLiteral("自检H-区间终点外"), base + 5000, 0);
        const int i = store.addTask(QStringLiteral("自检I-无截止"), 0, 0);
        const int j = store.addTask(QStringLiteral("自检J-区间内已完成"), base + 2000, 0);
        check(g > 0 && h > 0 && i > 0 && j > 0, "add range test tasks");
        store.setTaskDone(j, true);
        const QVariantList range = store.tasksBetween(base + 1000, base + 5000);
        check(indexOf(range, g) >= 0, "tasksBetween includes start boundary");
        check(indexOf(range, j) >= 0, "tasksBetween includes completed task in range");
        check(indexOf(range, h) < 0, "tasksBetween excludes end boundary");
        check(indexOf(range, i) < 0, "tasksBetween excludes no-due task");
        const QVariantList emptyRange = store.tasksBetween(base + 5000, base + 6000);
        check(indexOf(emptyRange, h) >= 0 && indexOf(emptyRange, g) < 0, "tasksBetween [5000,6000)");
        store.removeTask(g);
        store.removeTask(h);
        store.removeTask(i);
        store.removeTask(j);
    }

    // ---- DailyStore：每日固定日程 / 每日重复待办 / 提醒 ----
    {
        DailyStore daily(dbPath);
        check(daily.isOpen(), "DailyStore open");

        // 固定日程 CRUD + 校验
        const int r1 = daily.addRoutine(QStringLiteral("自检固定日程A"), 480, 540, false);
        const int r2 = daily.addRoutine(QStringLiteral("自检固定日程B"), 600, 660, false);
        check(r1 > 0 && r2 > 0, "add routines");
        check(daily.addRoutine(QStringLiteral("  "), 480, 540, false) == -1, "reject empty routine title");
        check(daily.addRoutine(QStringLiteral("x"), 600, 600, false) == -1, "reject start == end");
        check(daily.addRoutine(QStringLiteral("x"), 600, 540, false) == -1, "reject start > end");
        check(daily.addRoutine(QStringLiteral("x"), 0, 1441, false) == -1, "reject end > 1440");
        auto routines = daily.routines();
        check(indexOf(routines, r1) >= 0 && indexOf(routines, r2) >= 0, "routines readback");
        check(indexOf(routines, r1) < indexOf(routines, r2), "routines sorted by start");
        check(daily.updateRoutine(r1, QStringLiteral("自检固定日程A2"), 490, 550, true), "update routine");
        routines = daily.routines();
        check(routines.at(indexOf(routines, r1)).toMap().value(QStringLiteral("title")).toString()
                  == QStringLiteral("自检固定日程A2")
                  && routines.at(indexOf(routines, r1)).toMap().value(QStringLiteral("startMinute")).toInt() == 490
                  && routines.at(indexOf(routines, r1)).toMap().value(QStringLiteral("remind")).toBool(),
              "routine update readback");
        check(daily.setRoutineEnabled(r2, false) && !daily.routines().at(indexOf(daily.routines(), r2)).toMap()
                  .value(QStringLiteral("enabled")).toBool(), "routine disable");

        // 到点提醒：只提醒启用 + 开启提醒 + 当天未提醒且在 30 分钟宽限内
        const QDate d0(2027, 1, 2);
        const qint64 tDue = QDateTime(d0, QTime(10, 5, 0)).toMSecsSinceEpoch();
        const int rDue = daily.addRoutine(QStringLiteral("自检提醒-正点"), 600, 660, true);
        const int rLate = daily.addRoutine(QStringLiteral("自检提醒-超过宽限"), 570, 620, true);
        const int rOff = daily.addRoutine(QStringLiteral("自检提醒-已停用"), 600, 660, true);
        daily.setRoutineEnabled(rOff, false);
        QList<DailyRoutine> dueList = daily.takeDueRoutineReminders(tDue);
        bool hasDue = false, hasLate = false, hasOff = false;
        for (const DailyRoutine &r : dueList) {
            if (r.id == rDue) hasDue = true;
            if (r.id == rLate) hasLate = true;
            if (r.id == rOff) hasOff = true;
        }
        check(hasDue && !hasLate && !hasOff, "routine reminder only within grace window and enabled");
        dueList = daily.takeDueRoutineReminders(tDue);
        bool secondTime = false;
        for (const DailyRoutine &r : dueList) if (r.id == rDue) secondTime = true;
        check(!secondTime, "routine reminder only once per day");
        check(daily.updateRoutine(rDue, QStringLiteral("自检提醒-正点"), 610, 660, true), "update routine time");
        const qint64 tAfterEdit = QDateTime(d0, QTime(10, 12, 0)).toMSecsSinceEpoch();
        dueList = daily.takeDueRoutineReminders(tAfterEdit);
        bool afterEdit = false;
        for (const DailyRoutine &r : dueList) if (r.id == rDue) afterEdit = true;
        check(afterEdit, "routine reminder re-arms after time change");
        check(daily.removeRoutine(rDue) && daily.removeRoutine(rLate) && daily.removeRoutine(rOff),
              "remove routine test data");
        check(daily.removeRoutine(r1) && daily.removeRoutine(r2), "remove routine readback data");
        check(indexOf(daily.routines(), r1) < 0 && indexOf(daily.routines(), rDue) < 0, "routines cleanup");

        // 每日重复待办：增删改、启用停用、当天完成、次日重置、删除清理历史
        const QString dayA = QStringLiteral("2027-01-02");
        const QString dayB = QStringLiteral("2027-01-03");
        const int dt1 = daily.addDailyTask(QStringLiteral("自检每日任务A"));
        const int dt2 = daily.addDailyTask(QStringLiteral("自检每日任务B"));
        check(dt1 > 0 && dt2 > 0, "add daily tasks");
        check(daily.addDailyTask(QStringLiteral("   ")) == -1, "reject empty daily task title");
        QVariantList dl = daily.dailyTasks(dayA);
        check(indexOf(dl, dt1) >= 0 && indexOf(dl, dt2) >= 0, "daily tasks readback");
        check(indexOf(dl, dt1) < indexOf(dl, dt2), "daily tasks sorted by sort_order");
        check(!dl.at(indexOf(dl, dt1)).toMap().value(QStringLiteral("doneToday")).toBool(),
              "daily task not done initially");
        check(daily.setDailyTaskDone(dt1, dayA, true), "mark daily task done");
        check(daily.dailyTasks(dayA).at(indexOf(daily.dailyTasks(dayA), dt1)).toMap()
                  .value(QStringLiteral("doneToday")).toBool(), "daily task done today");
        check(!daily.dailyTasks(dayB).at(indexOf(daily.dailyTasks(dayB), dt1)).toMap()
                  .value(QStringLiteral("doneToday")).toBool(), "daily task resets next day");
        check(daily.setDailyTaskDone(dt1, dayA, false) && !daily.dailyTasks(dayA).at(indexOf(daily.dailyTasks(dayA), dt1))
                  .toMap().value(QStringLiteral("doneToday")).toBool(), "uncheck daily task today");
        check(daily.setDailyTaskDone(dt1, dayA, true), "re-mark daily task done");
        check(daily.updateDailyTaskTitle(dt1, QStringLiteral("自检每日任务A2"))
                  && daily.dailyTasks(dayA).at(indexOf(daily.dailyTasks(dayA), dt1)).toMap()
                  .value(QStringLiteral("title")).toString() == QStringLiteral("自检每日任务A2"),
              "daily task rename");
        check(daily.setDailyTaskEnabled(dt2, false)
                  && !daily.dailyTasks(dayA).at(indexOf(daily.dailyTasks(dayA), dt2)).toMap()
                  .value(QStringLiteral("enabled")).toBool(), "daily task disable");
        check(daily.removeDailyTask(dt1), "remove daily task");
        dl = daily.dailyTasks(dayA);
        check(indexOf(dl, dt1) < 0, "daily task removed from list");
        // 删除后重新添加同名任务不应继承旧的完成记录（旧 log 已清理）
        const int dt3 = daily.addDailyTask(QStringLiteral("自检每日任务A2"));
        check(dt3 > 0 && !daily.dailyTasks(dayA).at(indexOf(daily.dailyTasks(dayA), dt3)).toMap()
                  .value(QStringLiteral("doneToday")).toBool(), "removed daily task log cleaned");
        check(daily.removeDailyTask(dt2) && daily.removeDailyTask(dt3), "daily tasks cleanup");
    }

    qInfo() << "SELFTEST" << (ok ? "PASS" : "FAIL");
    return ok;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Euchien"));
    app.setApplicationName(QStringLiteral("MYTODOList"));
    app.setApplicationDisplayName(QStringLiteral("待办事项"));
    app.setApplicationVersion(QStringLiteral(MYTODO_APP_VERSION));
    app.setQuitOnLastWindowClosed(false); // 关闭窗口 = 隐藏到托盘

    // 便携包：exe 同目录有 portable.flag 时，数据/设置/日志写到 exe 同目录；
    // 开发构建没有该标记，继续写项目目录。若项目目录不存在（换机器运行），也退回 exe 同目录。
    const QString appDir = QCoreApplication::applicationDirPath();
    QString projectDir = QStringLiteral(MYTODO_PROJECT_DIR);
    if (QFileInfo::exists(appDir + QStringLiteral("/portable.flag")) || !QDir(projectDir).exists())
        projectDir = appDir;
    QDir().mkpath(projectDir);
    g_logPath = projectDir + QStringLiteral("/todo.log");
    qInstallMessageHandler(fileMessageHandler);
    qInfo() << "data dir:" << projectDir << "version:" << QCoreApplication::applicationVersion();

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    bool selftest = false;
    bool smokeTest = false;
    QString selftestDb;
    bool openSettings = false;
    QString shotPath;
    int waitMs = 1500;
    const QStringList args = QCoreApplication::arguments();
    for (const QString &a : args) {
        if (a == QLatin1String("--selftest"))
            selftest = true;
        else if (a == QLatin1String("--smoke-test"))
            smokeTest = true;
        else if (a == QLatin1String("--open-settings"))
            openSettings = true;
        else if (a.startsWith(QLatin1String("--shot=")))
            shotPath = a.mid(QStringLiteral("--shot=").size());
        else if (a.startsWith(QLatin1String("--selftest-db=")))
            selftestDb = a.mid(QStringLiteral("--selftest-db=").size());
        else if (a.startsWith(QLatin1String("--wait-ms="))) {
            bool ok = false;
            const int v = a.mid(QStringLiteral("--wait-ms=").size()).toInt(&ok);
            if (ok && v >= 100)
                waitMs = v;
        }
    }

    if (selftest) {
        const QString dbPath = selftestDb.isEmpty() ? projectDir + QStringLiteral("/todo.db") : selftestDb;
        const bool ok = runSelftest(dbPath);
        return ok ? 0 : 1;
    }

    AppController controller(projectDir);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("Backend"), &controller);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("MYTODOList", QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty())
        return -1;

    if (auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first()))
        qInfo() << "window flags:" << w->flags() << "geometry:" << w->geometry();

    if (openSettings) {
        QObject *root = engine.rootObjects().first();
        QTimer::singleShot(0, root, [root]() {
            const bool ok = QMetaObject::invokeMethod(root, "openSettings");
            qInfo() << "open settings requested:" << ok;
        });
    }

    if (smokeTest || !shotPath.isEmpty()) {
        QTimer::singleShot(waitMs, &app, [&engine, shotPath]() {
            if (!shotPath.isEmpty()) {
                if (auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first())) {
                    const QImage img = win->grabWindow();
                    if (img.isNull())
                        qWarning() << "grabWindow returned null image";
                    else if (!img.save(shotPath))
                        qWarning() << "failed to save screenshot:" << shotPath;
                    else
                        qInfo() << "screenshot saved:" << shotPath << img.size();
                } else {
                    qWarning() << "root object is not a QQuickWindow";
                }
            }
            QCoreApplication::quit();
        });
    }

    return app.exec();
}

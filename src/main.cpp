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

bool runSelftest(const QString &projectDir)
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

    // ---- TaskStore CRUD + 排序 ----
    TaskStore store(projectDir + QStringLiteral("/todo.db"));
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
    }
    store.removeTask(a);
    store.removeTask(b);
    const QVariantList left = store.tasks(QStringLiteral("auto"));
    check(indexOf(left, a) < 0 && indexOf(left, b) < 0, "cleanup test tasks");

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
        else if (a.startsWith(QLatin1String("--wait-ms="))) {
            bool ok = false;
            const int v = a.mid(QStringLiteral("--wait-ms=").size()).toInt(&ok);
            if (ok && v >= 100)
                waitMs = v;
        }
    }

    if (selftest) {
        const bool ok = runSelftest(projectDir);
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

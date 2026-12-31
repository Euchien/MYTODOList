#include "TimeParser.h"

#include <QDate>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QRegularExpression>
#include <QTime>

namespace {

// 中文数字（0-999 足够时间/日期场景）解析
int convertChineseNumber(const QString &s, bool *ok)
{
    static const QHash<QChar, int> map = {
        {QChar(0x96F6), 0}, // 零
        {QChar(0x3007), 0}, // 〇
        {QChar(0x4E00), 1}, // 一
        {QChar(0x4E8C), 2}, // 二
        {QChar(0x4E24), 2}, // 两
        {QChar(0x4E09), 3}, // 三
        {QChar(0x56DB), 4}, // 四
        {QChar(0x4E94), 5}, // 五
        {QChar(0x516D), 6}, // 六
        {QChar(0x4E03), 7}, // 七
        {QChar(0x516B), 8}, // 八
        {QChar(0x4E5D), 9}, // 九
    };
    *ok = false;
    if (s.isEmpty())
        return 0;
    int total = 0;
    int current = 0;
    bool any = false;
    for (const QChar ch : s) {
        if (ch == QChar(0x5341)) { // 十
            if (current == 0)
                current = 1;
            current *= 10;
            any = true;
        } else if (ch == QChar(0x767E)) { // 百
            if (current == 0)
                current = 1;
            total += current * 100;
            current = 0;
            any = true;
        } else if (map.contains(ch)) {
            current += map.value(ch);
            any = true;
        } else {
            return 0;
        }
    }
    total += current;
    *ok = any;
    return total;
}

// 把紧挨着时间/日期单位的中文数字转为阿拉伯数字（如 三点 -> 3点，三十分 -> 30分）
QString convertNumRuns(const QString &s)
{
    const QString nums = QStringLiteral("零〇一二两三四五六七八九十百");
    const QString units = QStringLiteral("点时分秒天日周月号个小钟");
    QString out;
    out.reserve(s.size());
    int i = 0;
    while (i < s.size()) {
        if (nums.contains(s.at(i))) {
            int j = i;
            while (j < s.size() && nums.contains(s.at(j)))
                ++j;
            const QString run = s.mid(i, j - i);
            bool ok = false;
            const int val = convertChineseNumber(run, &ok);
            const QChar next = j < s.size() ? s.at(j) : QChar();
            if (ok && units.contains(next))
                out += QString::number(val);
            else
                out += run;
            i = j;
        } else {
            out += s.at(i);
            ++i;
        }
    }
    return out;
}

// 周一/星期三/礼拜五/下周三 -> 星期1..星期7 / 下星期N
QString convertWeekdays(const QString &s)
{
    static const QHash<QChar, int> map = {
        {QChar(0x4E00), 1}, {QChar(0x4E8C), 2}, {QChar(0x4E09), 3}, {QChar(0x56DB), 4},
        {QChar(0x4E94), 5}, {QChar(0x516D), 6}, {QChar(0x65E5), 7}, {QChar(0x5929), 7},
    };
    const QRegularExpression re(QStringLiteral("(下)?(?:星期|周|礼拜)([一二三四五六日天])"));
    QString out;
    int last = 0;
    auto it = re.globalMatch(s);
    while (it.hasNext()) {
        const auto m = it.next();
        out += s.mid(last, m.capturedStart() - last);
        const bool next = !m.captured(1).isEmpty();
        out += next ? QStringLiteral("下星期") : QStringLiteral("星期");
        out += QString::number(map.value(m.captured(2).at(0)));
        last = m.capturedEnd();
    }
    out += s.mid(last);
    return out;
}

QString prepareText(QString s)
{
    // 常见词形
    s.replace(QStringLiteral("今晚"), QStringLiteral("今天 晚上"));
    s.replace(QStringLiteral("明晚"), QStringLiteral("明天 晚上"));
    s.replace(QStringLiteral("明早"), QStringLiteral("明天 早上"));
    s.replace(QStringLiteral("今早"), QStringLiteral("今天 早上"));
    s.replace(QStringLiteral("明儿"), QStringLiteral("明天"));
    s.replace(QStringLiteral("今日"), QStringLiteral("今天"));
    s.replace(QStringLiteral("明日"), QStringLiteral("明天"));

    s = convertWeekdays(s);

    // 点钟的常见口语
    s.replace(QStringLiteral("点半"), QStringLiteral("点30分"));
    s.replace(QStringLiteral("点一刻"), QStringLiteral("点15分"));
    s.replace(QStringLiteral("点三刻"), QStringLiteral("点45分"));
    s.replace(QStringLiteral("点整"), QStringLiteral("点00分"));
    s.replace(QStringLiteral("一刻钟"), QStringLiteral("15分钟"));
    s.replace(QStringLiteral("三刻钟"), QStringLiteral("45分钟"));

    s = convertNumRuns(s);

    // 半小时 / 一个半小时 / 两个半小时
    const QRegularExpression halfWithNum(QStringLiteral("([0-9]+(?:\\.[0-9]+)?)\\s*个?\\s*半\\s*个?\\s*小时"));
    s.replace(halfWithNum, QStringLiteral("\\1小时30分钟"));
    const QRegularExpression halfHour(QStringLiteral("半\\s*个?\\s*小时"));
    s.replace(halfHour, QStringLiteral("30分钟"));

    return s.simplified();
}

// 相对时间：一分钟后 / 半小时后 / 两小时三十分后 / 3天后 ...
bool tryParseRelative(const QString &s, qint64 nowMs, qint64 *out)
{
    QString body = s;
    bool rel = false;
    if (body.endsWith(QStringLiteral("之后"))) {
        body.chop(2);
        rel = true;
    } else if (body.endsWith(QStringLiteral("以后"))) {
        body.chop(2);
        rel = true;
    } else if (body.endsWith(QStringLiteral("后"))) {
        body.chop(1);
        rel = true;
    }
    if (!rel)
        return false;
    body = body.trimmed();
    if (body.isEmpty())
        return false;

    const QRegularExpression re(QStringLiteral(
        "([0-9]+(?:\\.[0-9]+)?)\\s*(秒钟|秒|分钟|分|小时|个小时|钟头|个钟头|天|日|周|星期|礼拜)"));
    auto it = re.globalMatch(body);
    qint64 total = 0;
    int lastEnd = 0;
    int count = 0;
    while (it.hasNext()) {
        const auto m = it.next();
        if (!body.mid(lastEnd, m.capturedStart() - lastEnd).trimmed().isEmpty())
            return false;
        const double n = m.captured(1).toDouble();
        const QString u = m.captured(2);
        qint64 mult = 0;
        if (u == QStringLiteral("秒") || u == QStringLiteral("秒钟"))
            mult = 1000;
        else if (u == QStringLiteral("分钟") || u == QStringLiteral("分"))
            mult = 60000;
        else if (u == QStringLiteral("小时") || u == QStringLiteral("个小时")
                 || u == QStringLiteral("钟头") || u == QStringLiteral("个钟头"))
            mult = 3600000;
        else if (u == QStringLiteral("天") || u == QStringLiteral("日"))
            mult = 86400000;
        else
            mult = 7 * 86400000;
        total += qRound64(n * double(mult));
        lastEnd = m.capturedEnd();
        ++count;
    }
    if (count == 0 || !body.mid(lastEnd).trimmed().isEmpty())
        return false;
    *out = nowMs + total;
    return true;
}

} // namespace

namespace TimeParser {

QString normalize(const QString &input)
{
    QString out;
    out.reserve(input.size());
    for (const QChar c : input) {
        const ushort u = c.unicode();
        if (u == 0x3000) {                    // 全角空格
            out += QLatin1Char(' ');
            continue;
        }
        if (u >= 0xFF01 && u <= 0xFF5E) {      // 全角 ASCII（！..～）
            out += QChar(ushort(u - 0xFEE0));
            continue;
        }
        switch (u) {
        case 0x3001:                          // 、
            out += QLatin1Char(' ');
            break;
        case 0x3002:                          // 。
            out += QLatin1Char('.');
            break;
        case 0x2013: case 0x2014: case 0x2212: // – — −
            out += QLatin1Char('-');
            break;
        case 0x00A0:
            out += QLatin1Char(' ');
            break;
        default:
            out += c;
            break;
        }
    }
    return out.simplified();
}

namespace {

struct ParsedTime {
    qint64 ms = 0;        // 0 = 空输入；-1 = 无法解析；>0 = 毫秒时间戳
    bool hasTime = false; // 是否指定了具体时刻（相对时间/时刻/时段词）；只写日期为 false
};

// 截止日期与提醒共用这一套识别入口，避免两套规则漂移
ParsedTime parseImpl(const QString &text)
{
    const QString normalized = normalize(text);
    if (normalized.isEmpty())
        return {};

    const QDateTime now = QDateTime::currentDateTime();
    const qint64 nowMs = now.toMSecsSinceEpoch();
    QString s = prepareText(normalized);

    qint64 rel = 0;
    if (tryParseRelative(s, nowMs, &rel))
        return {rel, true};

    bool dateExplicit = false;
    QDate date = now.date();

    // 日期词（长词优先）
    struct WordDate { QString w; int add; };
    const QList<WordDate> words = {
        {QStringLiteral("大后天"), 3}, {QStringLiteral("后天"), 2},
        {QStringLiteral("明天"), 1}, {QStringLiteral("今天"), 0},
    };
    for (const WordDate &wd : words) {
        if (s.contains(wd.w)) {
            date = now.date().addDays(wd.add);
            s.remove(wd.w);
            dateExplicit = true;
            break;
        }
    }

    // 星期几（含 下周X）
    if (!dateExplicit) {
        const QRegularExpression wre(QStringLiteral("(下)?星期([1-7])"));
        const auto m = wre.match(s);
        if (m.hasMatch()) {
            const bool nextWeek = !m.captured(1).isEmpty();
            const int target = m.captured(2).toInt(); // 1=周一 .. 7=周日
            const int cur = now.date().dayOfWeek();
            int delta = 0;
            if (nextWeek) {
                const int daysToNextMonday = (cur == 1) ? 7 : (8 - cur);
                delta = daysToNextMonday + (target - 1);
            } else {
                delta = (target - cur + 7) % 7;
            }
            date = now.date().addDays(delta);
            s.remove(m.captured(0));
            dateExplicit = true;
        }
    }

    // 数字日期
    if (!dateExplicit) {
        const QRegularExpression reFull(QStringLiteral("(\\d{4})\\s*[-/.]\\s*(\\d{1,2})\\s*[-/.]\\s*(\\d{1,2})"));
        const auto m = reFull.match(s);
        if (m.hasMatch()) {
            const QDate d(m.captured(1).toInt(), m.captured(2).toInt(), m.captured(3).toInt());
            if (!d.isValid())
                return {-1, false};
            date = d;
            s.remove(m.captured(0));
            dateExplicit = true;
        }
    }
    if (!dateExplicit) {
        const QRegularExpression reCn(QStringLiteral("(\\d{1,2})\\s*月\\s*(\\d{1,2})\\s*[日号]?"));
        const auto m = reCn.match(s);
        if (m.hasMatch()) {
            const int y = now.date().year();
            QDate d(y, m.captured(1).toInt(), m.captured(2).toInt());
            if (!d.isValid())
                return {-1, false};
            if (d < now.date())
                d = QDate(y + 1, d.month(), d.day());
            date = d;
            s.remove(m.captured(0));
            dateExplicit = true;
        }
    }
    if (!dateExplicit) {
        const QRegularExpression reShort(QStringLiteral("(\\d{1,2})\\s*[-/.]\\s*(\\d{1,2})"));
        const auto m = reShort.match(s);
        if (m.hasMatch()) {
            const int y = now.date().year();
            QDate d(y, m.captured(1).toInt(), m.captured(2).toInt());
            if (!d.isValid())
                return {-1, false};
            if (d < now.date())
                d = QDate(y + 1, d.month(), d.day());
            date = d;
            s.remove(m.captured(0));
            dateExplicit = true;
        }
    }

    // 时段词
    enum Period { PNone, PDawn, PMorning, PNoon, PAfternoon, PEvening };
    Period period = PNone;
    struct PWord { QString w; Period p; };
    const QList<PWord> pwords = {
        {QStringLiteral("凌晨"), PDawn}, {QStringLiteral("早上"), PMorning},
        {QStringLiteral("早晨"), PMorning}, {QStringLiteral("上午"), PMorning},
        {QStringLiteral("中午"), PNoon}, {QStringLiteral("下午"), PAfternoon},
        {QStringLiteral("傍晚"), PEvening}, {QStringLiteral("晚上"), PEvening},
        {QStringLiteral("夜里"), PEvening}, {QStringLiteral("夜间"), PEvening},
        {QStringLiteral("夜晚"), PEvening},
    };
    for (const PWord &pw : pwords) {
        const int idx = s.indexOf(pw.w);
        if (idx >= 0) {
            period = pw.p;
            s.remove(idx, pw.w.size());
            break;
        }
    }

    // 时间
    bool hasTime = false;
    bool explicitTime = false; // 用户明确给了时刻/时段（只写日期时为 false）
    bool isClockForm = false;  // 用“点/时”口语写法（非 24 小时冒号写法）
    int hour = -1, minute = 0, sec = 0;
    const QRegularExpression reColon(QStringLiteral("(\\d{1,2})\\s*:\\s*(\\d{2})(?:\\s*:\\s*(\\d{2}))?"));
    auto m = reColon.match(s);
    if (m.hasMatch()) {
        hour = m.captured(1).toInt();
        minute = m.captured(2).toInt();
        if (!m.captured(3).isEmpty())
            sec = m.captured(3).toInt();
        hasTime = true;
        explicitTime = true;
    } else {
        const QRegularExpression reClock(QStringLiteral("(\\d{1,2})\\s*[点时]\\s*(?:(\\d{1,2})\\s*分?)?"));
        m = reClock.match(s);
        if (m.hasMatch()) {
            hour = m.captured(1).toInt();
            if (!m.captured(2).isEmpty())
                minute = m.captured(2).toInt();
            hasTime = true;
            explicitTime = true;
            isClockForm = true;
        }
    }

    bool addDay = false;
    if (hasTime) {
        switch (period) {
        case PDawn:
            if (hour == 12)
                hour = 0;
            break;
        case PNoon:
            if (hour >= 1 && hour <= 5)
                hour += 12;
            break;
        case PAfternoon:
            if (hour < 12)
                hour += 12;
            break;
        case PEvening:
            if (hour >= 1 && hour < 12)
                hour += 12;
            else if (hour == 12) {
                hour = 0;
                addDay = true;
            }
            break;
        case PMorning:
        case PNone:
        default:
            break;
        }
        // 口语“三点半/三点”且没有时段词：1-6 点按下午理解（明天三点半 -> 15:30）
        if (period == PNone && isClockForm && hour >= 1 && hour <= 6)
            hour += 12;
    } else {
        if (period != PNone) {
            hasTime = true;
            switch (period) {
            case PDawn: hour = 6; break;
            case PMorning: hour = 9; break;
            case PNoon: hour = 12; break;
            case PAfternoon: hour = 15; break;
            case PEvening: hour = 20; break;
            default: hour = 9; break;
            }
            minute = 0;
            sec = 0;
            explicitTime = true;
        } else if (dateExplicit) {
            hasTime = true;
            hour = 9;
            minute = 0;
            sec = 0;
        } else {
            return {-1, false};
        }
    }

    if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || sec < 0 || sec > 59)
        return {-1, false};
    const QTime t(hour, minute, sec);
    if (!t.isValid())
        return {-1, false};
    QDateTime dt(date, t);
    if (!dt.isValid())
        return {-1, false};
    if (addDay)
        dt = dt.addDays(1);

    // 只写了时间（没写日期）：已经过了就顺延到明天同一时间
    if (!dateExplicit && dt <= now)
        dt = dt.addDays(1);

    return {dt.toMSecsSinceEpoch(), explicitTime};
}

} // namespace

qint64 parseDateTime(const QString &text)
{
    return parseImpl(text).ms;
}

qint64 parseDate(const QString &text)
{
    const ParsedTime p = parseImpl(text);
    if (p.ms <= 0)
        return p.ms;
    if (p.hasTime)
        return p.ms; // 显式时刻/相对时间：按用户写的时间点作为截止时刻
    const QDate d = QDateTime::fromMSecsSinceEpoch(p.ms).date();
    return QDateTime(d, QTime(23, 59, 59, 999)).toMSecsSinceEpoch();
}

int parseTimeOfDay(const QString &text, bool allowEndOfDay)
{
    const QString normalized = normalize(text);
    if (normalized.isEmpty())
        return -1;
    if (allowEndOfDay && normalized == QLatin1String("24:00"))
        return 1440;
    const QString s = prepareText(normalized);
    static const QRegularExpression re(QStringLiteral(
        "^(?:(?:凌晨|早上|早晨|上午|中午|下午|傍晚|晚上|夜里|夜间|夜晚)\\s*)?"
        "(?:\\d{1,2}\\s*:\\s*\\d{2}|\\d{1,2}\\s*[点时]\\s*(?:\\d{1,2}\\s*分?)?)$"));
    if (!re.match(s).hasMatch())
        return -1;
    const ParsedTime p = parseImpl(s);
    if (p.ms <= 0)
        return -1;
    const QTime t = QDateTime::fromMSecsSinceEpoch(p.ms).time();
    return t.hour() * 60 + t.minute();
}

QString formatMinutes(int minutes)
{
    if (minutes < 0 || minutes > 1440)
        return QString();
    if (minutes == 1440)
        return QStringLiteral("24:00");
    return QStringLiteral("%1:%2")
        .arg(minutes / 60, 2, 10, QLatin1Char('0'))
        .arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

QString formatDue(qint64 dueAt)
{
    if (dueAt <= 0)
        return QString();
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(dueAt);
    const QDate d = dt.date();
    const QDate today = QDate::currentDate();
    QString ds;
    if (d == today)
        ds = QStringLiteral("今天");
    else if (d == today.addDays(1))
        ds = QStringLiteral("明天");
    else if (d.year() == today.year())
        ds = d.toString("MM-dd");
    else
        ds = d.toString("yyyy-MM-dd");
    // 只写日期（日历/“明天”）按当天结束算，不显示时间；明确指定时间点时显示到分钟
    const QTime t = dt.time();
    if (!(t.hour() == 23 && t.minute() == 59 && t.second() == 59))
        ds += QStringLiteral(" ") + t.toString("HH:mm");
    return ds;
}

QString formatReminder(qint64 remindAt)
{
    if (remindAt <= 0)
        return QString();
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(remindAt);
    const QDate d = dt.date();
    const QDate today = QDate::currentDate();
    QString ds;
    if (d == today)
        ds = QStringLiteral("今天");
    else if (d == today.addDays(1))
        ds = QStringLiteral("明天");
    else if (d.year() == today.year())
        ds = d.toString("MM-dd");
    else
        ds = d.toString("yyyy-MM-dd");
    return ds + " " + dt.time().toString("HH:mm");
}

QString toDateInput(qint64 dueAt)
{
    if (dueAt <= 0)
        return QString();
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(dueAt);
    const QTime t = dt.time();
    // 与 formatDue 一致：只写日期的截止（当天 23:59:59）回填成纯日期，指明了时间点的保留到分钟
    if (t.hour() == 23 && t.minute() == 59 && t.second() == 59)
        return dt.date().toString("yyyy-MM-dd");
    return dt.toString("yyyy-MM-dd HH:mm");
}

QString toDateTimeInput(qint64 remindAt)
{
    if (remindAt <= 0)
        return QString();
    return QDateTime::fromMSecsSinceEpoch(remindAt).toString("yyyy-MM-dd HH:mm");
}

} // namespace TimeParser

#pragma once

#include <QString>
#include <QtGlobal>

// 纯函数式日期/时间解析与格式化（不依赖窗口、数据库、UI，便于单元测试与复用）
namespace TimeParser {

// 全角 -> 半角、空白折叠、trim（不改变中文文字本身）
QString normalize(const QString &input);

// 返回：0 = 空输入；-1 = 无法解析；>0 = 毫秒时间戳
// 两者共用同一套自然语言识别（全角归一化、相对时间、明天三点半、星期、绝对格式等）：
qint64 parseDate(const QString &text);       // 截止时间：只写日期→当天 23:59:59.999；写明时刻/相对时间→按该时刻
qint64 parseDateTime(const QString &text);   // 提醒时间：只写日期→当天 09:00；其余按解析时刻

// 把“时刻”文本解析成当天分钟数（0..1439）；失败返回 -1。
// 支持 HH:mm、H点、八点、早上8点、下午3点半等；allowEndOfDay=true 时 24:00 返回 1440。
int parseTimeOfDay(const QString &text, bool allowEndOfDay = false);
QString formatMinutes(int minutes);   // 0..1440 -> HH:mm

QString formatDue(qint64 dueAt);
QString formatReminder(qint64 remindAt);
QString toDateInput(qint64 dueAt);
QString toDateTimeInput(qint64 remindAt);

} // namespace TimeParser

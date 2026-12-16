#include "StartupManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace {
const wchar_t kRunSubKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t kRunValueName[] = L"MYTODOList";
}

QString StartupManager::commandLine()
{
    const QString exe = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    return QStringLiteral("\"%1\"").arg(exe);
}

bool StartupManager::isEnabled()
{
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunSubKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return false;
    wchar_t buf[4096];
    DWORD size = sizeof(buf);
    DWORD type = 0;
    const LONG r = RegQueryValueExW(key, kRunValueName, nullptr, &type,
                                    reinterpret_cast<LPBYTE>(buf), &size);
    RegCloseKey(key);
    if (r != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ))
        return false;
    const int len = size > sizeof(wchar_t) ? int(size / sizeof(wchar_t)) - 1 : 0;
    const QString value = QString::fromWCharArray(buf, len).trimmed();
    return value.compare(commandLine(), Qt::CaseInsensitive) == 0;
}

bool StartupManager::setEnabled(bool enabled)
{
    if (enabled) {
        HKEY key = nullptr;
        const LONG openResult = RegCreateKeyExW(HKEY_CURRENT_USER, kRunSubKey, 0, nullptr, 0,
                                                KEY_SET_VALUE, nullptr, &key, nullptr);
        if (openResult != ERROR_SUCCESS) {
            qWarning() << "autostart registry open failed:" << openResult;
            return false;
        }
        const std::wstring w = commandLine().toStdWString();
        const LONG r = RegSetValueExW(key, kRunValueName, 0, REG_SZ,
                                      reinterpret_cast<const BYTE *>(w.c_str()),
                                      DWORD((w.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(key);
        if (r != ERROR_SUCCESS) {
            qWarning() << "autostart registry write failed:" << r;
            return false;
        }
    } else {
        HKEY key = nullptr;
        LONG r = RegOpenKeyExW(HKEY_CURRENT_USER, kRunSubKey, 0, KEY_SET_VALUE, &key);
        if (r == ERROR_SUCCESS) {
            r = RegDeleteValueW(key, kRunValueName);
            RegCloseKey(key);
            if (r == ERROR_FILE_NOT_FOUND)
                r = ERROR_SUCCESS;
        } else if (r == ERROR_FILE_NOT_FOUND) {
            r = ERROR_SUCCESS;
        }
        if (r != ERROR_SUCCESS) {
            qWarning() << "autostart registry remove failed:" << r;
            return false;
        }
    }
    const bool ok = enabled ? isEnabled() : !isEnabled();
    qInfo() << "autostart" << (enabled ? "enabled" : "disabled") << "ok:" << ok
            << "command:" << commandLine();
    return ok;
}
#else
QString StartupManager::commandLine() { return QCoreApplication::applicationFilePath(); }
bool StartupManager::isEnabled() { return false; }
bool StartupManager::setEnabled(bool) { return false; }
#endif

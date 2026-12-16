#pragma once

#include <QString>

// 开机自启动（Windows: HKCU\Software\Microsoft\Windows\CurrentVersion\Run）
// 只操作当前用户，不需要管理员权限；非 Windows 平台返回 false。
class StartupManager
{
public:
    // 当前 exe 的启动命令（带引号，处理含空格路径）
    static QString commandLine();
    // 注册表里是否已存在指向当前 exe 的自启动项
    static bool isEnabled();
    // 开启/关闭自启动；写入后回读校验，失败返回 false
    static bool setEnabled(bool enabled);
};

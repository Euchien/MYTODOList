#pragma once

#include <QObject>

class QSystemTrayIcon;
class QMenu;
class QAction;

// 托盘层：只负责托盘图标/菜单与发出意图信号（切换显示、退出），不直接操作窗口或数据。
class TrayController : public QObject
{
    Q_OBJECT
public:
    explicit TrayController(QObject *parent = nullptr);
    ~TrayController() override;

    bool isAvailable() const;

signals:
    void toggleRequested();
    void quitRequested();

private:
    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_menu = nullptr;
    QAction *m_toggleAction = nullptr;
    QAction *m_quitAction = nullptr;
};

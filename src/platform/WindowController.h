#pragma once

#include <QObject>
#include <QString>
#include <QtGlobal>

class QTimer;
class QWindow;

// 窗口平台层：无边框拖动/缩放、z-order（普通/置顶/贴桌面）、毛玻璃背景、锁定、几何持久化。
// 不依赖任务数据或 QML 类型。
class WindowController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int pinMode READ pinMode NOTIFY pinModeChanged)
    Q_PROPERTY(bool locked READ locked NOTIFY lockedChanged)
    Q_PROPERTY(bool glass READ glass NOTIFY glassChanged)

public:
    explicit WindowController(const QString &settingsPath, QObject *parent = nullptr);

    int pinMode() const { return m_pinMode; }
    bool locked() const { return m_locked; }
    bool glass() const { return m_pinMode == 2; }

    Q_INVOKABLE void attachWindow(QObject *window);
    Q_INVOKABLE bool startMove(QObject *window);
    Q_INVOKABLE bool startResize(QObject *window, int edges);
    Q_INVOKABLE void setPinMode(int mode);
    Q_INVOKABLE void setLocked(bool locked);
    Q_INVOKABLE void bringToFront();
    Q_INVOKABLE void showWindow();
    Q_INVOKABLE void hideWindow();

    QWindow *window() const { return m_window; }

signals:
    void pinModeChanged();
    void lockedChanged();
    void glassChanged();

private:
    void applyZOrder();
    void applyBackdrop();
    void scheduleGeometrySave();
    void saveGeometryNow();

    QString m_settingsPath;
    QWindow *m_window = nullptr;
    QTimer *m_saveTimer = nullptr;
    int m_pinMode = 0;
    bool m_locked = false;
    QString m_backdropMethod;
};
